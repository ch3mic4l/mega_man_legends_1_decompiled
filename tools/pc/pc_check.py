#!/usr/bin/env python3
"""`make pc-check`: does the code that the native port builds compile for the PC, and does it keep the rules
that make it portable (docs/PLAN.md section 2.7, conventions C1-C8)?

    .venv/bin/python tools/pc/pc_check.py [-j N] [--update] [--root DIR] [--lint-only] [C_FILE ...]

1. **Compile.** Host `gcc -m64 -std=gnu17 -fsyntax-only -DVERSION_PC -DNON_MATCHING -DM2CTX -funsigned-char
   -Wint-to-pointer-cast -Wpointer-to-int-cast -Wtype-limits -Werror` on every `src/**/*.c` except LOGO's (LOGO.EXE is not
   part of the port). The preprocessor flags are the unit's own (`config/compilers.yaml`, as tools/m2ctx.py reads
   them) with `-DVERSION_US` replaced by `-DVERSION_PC`; `-undef` and `-nostdinc` are left out because the PC
   build includes the host's libc headers (include/psyq/libc.h). `-DM2CTX` makes `INCLUDE_ASM` empty (an
   asm-spliced function is a generated stub on the PC); `-funsigned-char` is the PS1 compilers' setting
   (config/compilers.yaml `char: unsigned`). Nothing is given to hide a warning: the two `-W` flags are on, and
   every warning is an error.
2. **Lint.** Rules `addr` (no literal PS1 address `0x80xxxxxx` / `0x1F80xxxx` outside include/memmap.h) and
   `otmask` (no `0xFFFFFF` / `0xFF000000` outside include/psyq/libgpu.h) are textual, over the comment- and
   string-stripped text of `src/**/*.c` and `include/**/*.h`. Rule `extern-ptr` (no `extern` data object whose type
   contains a pointer, directly or through a struct/union/typedef/inline aggregate, unless listed in
   config/pc_native_data.yaml) works on the unit as the compiler sees it: host `gcc -E` with the compile's flags,
   parsed by m2c's pycparser (`m2c_pycparser`, already pinned through m2c; the linemarkers give each declaration
   its source file and line). So `#if`, includes and macros are exact, a tag and a typedef of one name are two
   names, a typedef's declarators are separate, every unit has its own types, and every type name is resolved in
   the lexical scope where it stands (a block-scope typedef or tag, shadowing either way; an alias keeps the
   scope it was declared in). A function declaration (or an object of a function typedef) is not a data object;
   a function-pointer variable is one; `va_list` (`__builtin_va_list`, pointer fields on x86-64) is
   pointer-bearing, though a `va_list` parameter makes a function no object. A header under include/ that no
   compiled unit includes (the libgpu headers, LOGO's) is parsed on its own, after common.h when it exists, with
   the first unit's flags. A site is a declaration (file, line, and which of the same name on that line), so two
   on one line count twice, and one in a header counts once however many units include it.
   The sites that exist today are acknowledged in config/pc_lint_acknowledged.yaml as counts per rule, file and
   key (`addr`/`otmask`: the literal; `extern-ptr`: the declared name; `extern-bounds`: the extern name or
   `G1+G2` for a decl-vs-decl overlapping pair), so a line that moves does not matter;
   a count that is higher or a key that is not listed is a finding, a count that fell is a note (lower the list
   with --update). Rule `extern-bounds` (docs/pc-port.md, "Extern object-bounds and decl-vs-decl alias hazards")
   reuses the same AST and `UnitTypes` per unit in `src/main` and `src/ovl` to flag: (1) complete-type externs
   accessed past their declared size (casts, pointer arithmetic, indexing, deref, memcpy/memset/bzero, or call
   arguments passing `&scalar`/wider param), (2) incomplete-array externs (`extern T G[]`) accessed at negative
   offset or decremented from 0, and (3) distinct extern names (`G1 != G2`) in one function whose PS1-address
   byte ranges overlap with at least one store or non-const call argument. Excludes `PS1_A`/`ps1_from_host`/
   `ps1_to_host`, `PS1_SET_BYTE_PAIR` (0-offset byte stores on PC), and 1-byte `CdControl*`/`Cd_control_b_retry`.

Output: nothing for a file that is clean, one line per finding (`file:line: ...`), `note:` lines, last line one
summary. Exit 0 clean, 1 findings, 2 setup error (no gcc, no build for the unit configs, bad yaml, a unit the
parser rejects).
`--root DIR` checks another tree (a scratch copy of src/ and include/ and the two yaml files under config/);
the compiler settings still come from this one. `--lint-only` skips the compile and the unit settings (preprocessor
flags: `-Iinclude` only), so it needs no build: the tests use it on scratch trees. Limits: the literal rules are
textual (a literal in a `#if 0` block still counts); `extern-ptr` sees only the configuration of the flags it is
given (one `VERSION_PC` preprocess per unit).
"""
import argparse
import functools
import json
import os
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT))            # configure.py
sys.path.insert(0, str(ROOT / "tools"))  # m2ctx.py

ACK_FILE = "config/pc_lint_acknowledged.yaml"
NATIVE_FILE = "config/pc_native_data.yaml"

BASE_DEFS = ["-funsigned-char", "-DVERSION_PC", "-DNON_MATCHING", "-DM2CTX"]
GCC_FLAGS = ["-m64", "-std=gnu17", "-fsyntax-only", *BASE_DEFS, "-Wint-to-pointer-cast", "-Wpointer-to-int-cast", "-Wtype-limits", "-Werror"]
DROPPED_CPP_FLAGS = {"-undef", "-nostdinc"}
# top-level directories of src/ whose C files the compile (and the extern-ptr pass) skips: LOGO.EXE is not part of the
# port, and src/pc/ is the port's own runtime, built by tools/pc/configure_pc.py with -Werror (the literal rules
# still read it: lint_files)
NOT_CHECKED_UNITS = ("logo", "pc")

# rule -> (regex over stripped text, files exempt from it)
LITERAL_RULES = {
    "addr": (re.compile(r"(?<![0-9A-Za-z_])0[xX](?:80[0-9A-Fa-f]{6}|1[Ff]80[0-9A-Fa-f]{4})(?![0-9A-Fa-f])"),
             {"include/memmap.h"}),
    "otmask": (re.compile(r"(?<![0-9A-Za-z_])0[xX](?:[Ff]{6}|[Ff]{2}0{6})(?![0-9A-Fa-f])"),
               {"include/psyq/libgpu.h"}),
}
RULES = (*LITERAL_RULES, "extern-ptr", "extern-bounds")
RULE_TEXT = {
    "addr": "literal PS1 address {key}: use MEMMAP_PTR / SCRATCHPAD / a named object (include/memmap.h)",
    "otmask": "OT-link mask literal {key}: use the libgpu macros (include/psyq/libgpu.h)",
    "extern-ptr": "extern '{key}' has a type that contains a pointer: define it natively "
                  "(config/pc_native_data.yaml) or use a u32 field (C1)",
    "extern-bounds": "extern object-bounds / decl-vs-decl alias hazard '{key}': use one declared object, "
                     "an unsized [] view (pointer-vs-decl only), or PS1_P (docs/pc-port.md)",
}


class SetupError(Exception):
    """Environment or usage error (exit status 2)."""


# --- stripping comments and strings --------------------------------------------------------------------

def strip_text(text):
    """`text` with comments and string/character literals blanked (newlines kept, so a line number stays)."""
    out, i, n = [], 0, len(text)

    def blank(s):
        return NOT_NL.sub(" ", s)

    while i < n:
        m = STRIP_START.search(text, i)       # the next comment or literal; the text before it is kept as is
        if m is None:
            out.append(text[i:])
            break
        if m.start() > i:
            out.append(text[i:m.start()])
            i = m.start()
        if text.startswith("/*", i):
            j = text.find("*/", i + 2)
            j = n if j < 0 else j + 2
        elif text.startswith("//", i):
            j = text.find("\n", i)                # up to a newline that no backslash continues
            while j > 0 and text[j - 1] == "\\":
                j = text.find("\n", j + 1)
            j = n if j < 0 else j
        else:
            quote, j = text[i], i + 1
            while j < n and text[j] != quote and text[j] != "\n":
                j += 2 if text[j] == "\\" else 1
            j = min(j + 1, n)
        out.append(blank(text[i:j]))
        i = j
    return "".join(out)


STRIP_START = re.compile(r"/[*/]|[\"']")
NOT_NL = re.compile(r"[^\n]")


def line_of(text, pos):
    return text.count("\n", 0, pos) + 1


# --- the extern-ptr rule: a real C parser over the preprocessed unit -----------------------------------

MARKER = re.compile(r'^# \d+ "([^"]+)"', re.M)
# The host's `va_list` is `__builtin_va_list`, a one-element array of a struct with pointer fields on x86-64. The
# parser knows the name as a builtin type but not its layout, so the pass treats it as pointer-bearing by name.
VA_LIST = "__builtin_va_list"


def parse_unit(text, name):
    """The pycparser AST of preprocessed C `text` (linemarkers give every node its source file and line)."""
    from m2c_pycparser.c_parser import CParser
    from m2c_pycparser.plyparser import ParseError
    try:
        return CParser().parse(text, filename=name)
    except ParseError as e:
        raise SetupError(f"{name}: the C parser rejected the preprocessed unit: {e}") from None


class Scope:
    """One lexical scope: its struct/union tags and its typedef names (two namespaces, as in C). A typedef name
    maps to its declarator chain, or to None when an object or function of that name hides it."""
    __slots__ = ("parent", "tags", "typedefs")

    def __init__(self, parent=None):
        self.parent, self.tags, self.typedefs = parent, {}, {}

    def tag(self, name):
        s = self
        while s is not None:
            if name in s.tags:
                return s.tags[name]
            s = s.parent
        return None

    def typedef(self, name):
        s = self
        while s is not None:
            if name in s.typedefs:
                return s.typedefs[name]
            s = s.parent
        return None


class TagRec:
    """A struct/union type: its member declarations, None while the tag is only declared."""
    __slots__ = ("decls",)

    def __init__(self, decls=None):
        self.decls = decls


class UnitTypes:
    """The types of one translation unit and the `extern` objects in it. One walk in source order resolves, in
    the lexical scope where it stands, every typedef name (`tdef`: IdentifierType node -> the declarator chain it
    names, or None) and every struct/union (`rec`: node -> its TagRec), so a block-scope type, a shadowing
    typedef or tag, and a type named inside another declaration's scope all mean what the compiler takes them
    to mean; the pointer question is asked afterwards (`has_pointer`), when a tag declared first and defined later
    is complete."""

    def __init__(self, ast):
        from m2c_pycparser import c_ast
        self.ca = c_ast
        self.tdef = {}
        self.rec = {}
        self.externs = []       # the `extern` Decl nodes, in source order
        self._walk(ast)

    def _declare_tag(self, node, sc, forward):
        """Resolve the struct/union `node` in scope `sc`: a definition (or a bare `struct S;`) declares the tag here,
        completing an incomplete one of this scope (a bare `struct S;` keeps a record this scope already has);
        any other mention names the visible tag, else declares one here."""
        if id(node) in self.rec and node.decls is not None:
            return False                                 # a definition shared by several declarators: done
        rec = sc.tags.get(node.name) if node.name else None
        if node.decls is not None or forward:
            if rec is None or (rec.decls is not None and not forward):
                rec = TagRec()                           # a forward declaration keeps this scope's own record
            if node.name:
                sc.tags[node.name] = rec
            rec.decls = node.decls if node.decls is not None else rec.decls
        elif node.name:
            rec = sc.tag(node.name)
            if rec is None:
                rec = sc.tags[node.name] = TagRec()
        else:
            rec = TagRec()
        self.rec[id(node)] = rec
        return node.decls is not None

    def _walk(self, ast):
        ca = self.ca
        stack = [(ast, Scope())]
        while stack:
            n, sc = stack.pop()
            if n is None:                                # a deferred action: sc is a function to call
                sc()
                continue
            todo = []                                    # (node, scope) and (None, action), in source order
            if isinstance(n, ca.Compound):
                inner = Scope(sc)
                todo = [(c, inner) for _, c in n.children()]
            elif isinstance(n, ca.FuncDef):
                params = Scope(sc)
                ft = n.decl.type
                todo = [(ft.type, sc), (ft.args, params)]
                todo += [(d, params) for d in (n.param_decls or [])]
                todo.append((None, self._hide(sc, n.decl.name)))
                if n.body is not None:                   # the body shares the parameters' scope
                    todo += [(c, params) for c in (n.body.block_items or [])]
            elif isinstance(n, ca.FuncDecl):
                todo = [(n.type, sc), (n.args, Scope(sc))]
            elif isinstance(n, ca.Typedef):
                todo = [(n.type, sc), (None, lambda n=n, sc=sc: sc.typedefs.__setitem__(n.name, n.type))]
            elif isinstance(n, ca.Decl):
                if n.name is None and isinstance(n.type, (ca.Struct, ca.Union)) and n.type.name \
                        and n.type.decls is None:
                    self._declare_tag(n.type, sc, True)  # `struct S;` declares S in this scope
                    continue
                todo = [(n.type, sc), (n.bitsize, sc), (n.init, sc), (None, self._decl(n, sc))]
            elif isinstance(n, (ca.Struct, ca.Union)):
                if self._declare_tag(n, sc, False):
                    todo = [(d.type, sc) for d in n.decls]
            elif isinstance(n, ca.IdentifierType):
                self.tdef[id(n)] = sc.typedef(n.names[-1])
            else:
                todo = [(c, sc) for _, c in n.children()]
            stack.extend(reversed([t for t in todo if t[0] is not None or callable(t[1])]))

    @staticmethod
    def _hide(sc, name):
        """Action: an object or function `name` of this scope hides a typedef of the same name."""
        return lambda: name and sc.typedefs.__setitem__(name, None)

    def _decl(self, n, sc):
        def act():
            if n.name:
                sc.typedefs[n.name] = None
            if "extern" in (n.storage or []):
                self.externs.append(n)
        return act

    def is_function(self, t, seen=()):
        """True if `t`, the declared type of an object, is a function type (directly or through a typedef)."""
        ca = self.ca
        if isinstance(t, ca.FuncDecl):
            return True
        if isinstance(t, ca.TypeDecl) and isinstance(t.type, ca.IdentifierType):
            entry = self.tdef.get(id(t.type))
            return entry is not None and id(entry) not in seen and self.is_function(entry, (*seen, id(entry)))
        return False

    def has_pointer(self, t, seen=()):
        """True if an object of type `t` contains a pointer: a pointer (data or function), an array of them, a
        struct/union member of one, a `va_list`, through any typedef."""
        ca = self.ca
        if isinstance(t, ca.PtrDecl):
            return True
        if isinstance(t, (ca.ArrayDecl, ca.TypeDecl)):
            return self.has_pointer(t.type, seen)
        if isinstance(t, ca.IdentifierType):
            entry = self.tdef.get(id(t))
            if entry is None:
                return t.names[-1] == VA_LIST
            return id(entry) not in seen and self.has_pointer(entry, (*seen, id(entry)))
        if isinstance(t, (ca.Struct, ca.Union)):
            rec = self.rec.get(id(t))
            return (rec is not None and bool(rec.decls) and id(rec) not in seen
                    and any(self.has_pointer(d.type, (*seen, id(rec))) for d in rec.decls))
        return False


def extern_pointers(ast, in_tree, types=None):
    """{(file, name): {(line, n), ...}} of the `extern` data objects of the unit `ast` whose type contains a pointer
    (the n-th such declaration of that name on that line: a declaration's identity, so a repeated one counts, the
    same one seen through several units does not); `in_tree(path)` maps a linemarker path to a repo-relative one,
    or None for a file that is not ours."""
    if types is None:
        types = UnitTypes(ast)
    out, per_line = {}, {}
    for d in types.externs:
        if not d.name or types.is_function(d.type) or not types.has_pointer(d.type):
            continue
        rel = in_tree(d.coord.file)
        if rel is not None:
            n = per_line[(rel, d.name, d.coord.line)] = per_line.get((rel, d.name, d.coord.line), -1) + 1
            out.setdefault((rel, d.name), set()).add((d.coord.line, n))
    return out


# --- the extern-bounds rule: object-bounds & decl-vs-decl alias hazards (docs/pc-port.md) ---------------

# Known multi-byte callees that take u8*/void*/s16* pointers to a fixed-size record.
KNOWN_CALLEE_BYTES = {
    "Map_probe_move_blocked": 8,
    "Scene_apply_area_lock_rows": 8,
    "Map_cell_tile_attr": 6,
    "Scene_spawn_record": 20,
    "Scene_spawn_preserving_slot": 20,
    "Scene_spawn_list": 8,
}

# CD command helpers: only a one-byte Setmode parameter is exempt below.
ONE_BYTE_CALLEES = {
    "CdControl", "CdControlB", "CdControlF", "CdControlN", "Cd_control_b_retry",
}

MEM_FUNCS = {"memcpy": (0, 1, 2), "memmove": (0, 1, 2), "memset": (0, None, 2), "bzero": (0, None, 1)}

SYM_PROVIDE_RE = re.compile(r"PROVIDE\(\s*([A-Za-z_][A-Za-z0-9_]*)\s*=\s*ps1ram\s*\+\s*0x([0-9A-Fa-f]+)\s*\);")
SYM_TXT_RE = re.compile(r"^\s*([A-Za-z_][A-Za-z0-9_]*)\s*=\s*0x([0-9A-Fa-f]+)\s*;")
D_ADDR_RE = re.compile(r"^D_(80[0-9A-Fa-f]{6})(?:_view)?$")


def load_symbols(root):
    """Return (main_syms, ovl_syms, sym_hash) mapping symbol name -> 0x80XXXXXX PS1 address."""
    import hashlib
    h = hashlib.sha256()
    main_syms = {}
    syms_ld = root / "build" / "pc" / "syms.ld"
    if syms_ld.is_file():
        data = syms_ld.read_bytes()
        h.update(b"syms.ld\0" + data)
        for line in data.decode(errors="replace").splitlines():
            m = SYM_PROVIDE_RE.search(line)
            if m:
                main_syms[m.group(1)] = 0x80000000 + int(m.group(2), 16)
    for fname in ("symbols.us.main.txt", "symbols.us.main.extern.txt", "symbols.us.main.psyq.txt"):
        p = root / "config" / fname
        if p.is_file():
            data = p.read_bytes()
            h.update(fname.encode() + b"\0" + data)
            for line in data.decode(errors="replace").splitlines():
                m = SYM_TXT_RE.match(line)
                if m:
                    main_syms.setdefault(m.group(1), int(m.group(2), 16))
    ovl_syms = {}
    cfg_dir = root / "config"
    if cfg_dir.is_dir():
        for p in sorted(cfg_dir.glob("symbols.us.ovl.*.txt")):
            ovl = p.stem.split(".")[-1]
            data = p.read_bytes()
            h.update(p.name.encode() + b"\0" + data)
            d = {}
            for line in data.decode(errors="replace").splitlines():
                m = SYM_TXT_RE.match(line)
                if m:
                    d[m.group(1)] = int(m.group(2), 16)
            ovl_syms[ovl] = d
    return main_syms, ovl_syms, h.hexdigest()[:16]


def resolve_sym_addr(name, rel, main_syms, ovl_syms):
    parts = Path(rel).parts
    if len(parts) >= 3 and parts[0] == "src" and parts[1] == "ovl":
        ovl = parts[2]
        if ovl in ovl_syms and name in ovl_syms[ovl]:
            return ovl_syms[ovl][name]
    if name in main_syms:
        return main_syms[name]
    m = D_ADDR_RE.match(name)
    if m:
        return int(m.group(1), 16)
    return None


class TypeSizer:
    """Compute x86-64 (PC build) sizes, alignments, and struct field offsets using UnitTypes."""

    def __init__(self, types, ast):
        from m2c_pycparser import c_ast
        self.ca = c_ast
        self.types = types
        self.enums = {}
        self._size_cache = {}
        self._collect_enums(ast)

    def _collect_enums(self, node):
        if isinstance(node, self.ca.EnumeratorList):
            val = 0
            for e in node.enumerators:
                if e.value is not None:
                    v = self.eval_const(e.value)
                    if v is not None:
                        val = v
                self.enums[e.name] = val
                val += 1
            return
        for _, c in node.children():
            self._collect_enums(c)

    def eval_const(self, node):
        ca = self.ca
        if node is None:
            return None
        if isinstance(node, ca.Constant):
            if node.type in ("int", "long int", "unsigned int", "unsigned long int", "long long int", "unsigned long long int"):
                s = node.value.rstrip("uUlL")
                try:
                    return int(s, 0)
                except ValueError:
                    return None
            if node.type == "char":
                val = node.value.strip("'")
                if len(val) == 1:
                    return ord(val)
            return None
        if isinstance(node, ca.ID):
            return self.enums.get(node.name)
        if isinstance(node, ca.UnaryOp):
            if node.op == "sizeof":
                if isinstance(node.expr, ca.Typename):
                    sz, _ = self.size_align(node.expr.type)
                    return sz
                return None
            v = self.eval_const(node.expr)
            if v is None:
                return None
            if node.op == "-":
                return -v
            if node.op == "+":
                return +v
            if node.op == "~":
                return ~v
            return None
        if isinstance(node, ca.BinaryOp):
            l = self.eval_const(node.left)
            r = self.eval_const(node.right)
            if node.op == "*" and (l == 0 or r == 0):
                return 0
            if l is None or r is None:
                return None
            ops = {
                "+": lambda a, b: a + b,
                "-": lambda a, b: a - b,
                "*": lambda a, b: a * b,
                "/": lambda a, b: a // b if b else None,
                "%": lambda a, b: a % b if b else None,
                "<<": lambda a, b: a << b,
                ">>": lambda a, b: a >> b,
                "|": lambda a, b: a | b,
                "&": lambda a, b: a & b,
                "^": lambda a, b: a ^ b,
            }
            fn = ops.get(node.op)
            return fn(l, r) if fn else None
        if isinstance(node, ca.Cast):
            return self.eval_const(node.expr)
        return None

    def unwrap_typedef(self, t, seen=()):
        ca = self.ca
        while isinstance(t, ca.TypeDecl) and isinstance(t.type, ca.IdentifierType):
            entry = self.types.tdef.get(id(t.type))
            if entry is None or id(entry) in seen:
                break
            seen = (*seen, id(entry))
            t = entry
        return t

    def is_incomplete_array(self, t):
        t = self.unwrap_typedef(t)
        return isinstance(t, self.ca.ArrayDecl) and t.dim is None

    def is_array(self, t):
        return isinstance(self.unwrap_typedef(t), self.ca.ArrayDecl)

    def is_scalar(self, t):
        ca = self.ca
        t = self.unwrap_typedef(t)
        if isinstance(t, ca.PtrDecl):
            return True
        if isinstance(t, ca.TypeDecl) and isinstance(t.type, (ca.IdentifierType, ca.Enum)):
            return True
        return False

    def is_byte_or_void_ptr(self, t):
        ca = self.ca
        t = self.unwrap_typedef(t)
        if not isinstance(t, ca.PtrDecl):
            return False
        pt = self.unwrap_typedef(t.type)
        if isinstance(pt, ca.TypeDecl) and isinstance(pt.type, ca.IdentifierType):
            names = set(pt.type.names)
            return "void" in names or "char" in names
        return False

    def pointee_type(self, t):
        t = self.unwrap_typedef(t)
        if isinstance(t, (self.ca.PtrDecl, self.ca.ArrayDecl)):
            return t.type
        return None

    def size_align(self, t, seen=()):
        key = id(t)
        if key in self._size_cache:
            return self._size_cache[key]
        if key in seen:
            return (None, 1)
        res = self._compute_size_align(t, (*seen, key))
        self._size_cache[key] = res
        return res

    def _compute_size_align(self, t, seen):
        ca = self.ca
        if t is None:
            return (None, 1)
        if isinstance(t, ca.PtrDecl):
            return (8, 8)
        if isinstance(t, ca.FuncDecl):
            return (None, 1)
        if isinstance(t, ca.ArrayDecl):
            esz, eal = self.size_align(t.type, seen)
            if t.dim is None or esz is None:
                return (None, eal)
            n = self.eval_const(t.dim)
            return (esz * n, eal) if n is not None else (None, eal)
        if isinstance(t, ca.TypeDecl):
            return self.size_align(t.type, seen)
        if isinstance(t, ca.Enum):
            return (4, 4)
        if isinstance(t, ca.IdentifierType):
            entry = self.types.tdef.get(id(t))
            if entry is not None:
                return self.size_align(entry, seen)
            names = t.names
            if "void" in names:
                return (None, 1)
            if "double" in names:
                return (8, 8)
            if "float" in names:
                return (4, 4)
            if "_Bool" in names or "char" in names:
                return (1, 1)
            if "short" in names:
                return (2, 2)
            if "long" in names:
                return (8, 8)
            if "int" in names or "signed" in names or "unsigned" in names:
                return (4, 4)
            return (None, 1)
        if isinstance(t, (ca.Struct, ca.Union)):
            rec = self.types.rec.get(id(t))
            if rec is None or not rec.decls:
                return (None, 1)
            if isinstance(t, ca.Union):
                max_sz, max_al = 0, 1
                for d in rec.decls:
                    sz, al = self.size_align(d.type, seen)
                    if sz is None:
                        return (None, 1)
                    max_sz, max_al = max(max_sz, sz), max(max_al, al)
                return ((max_sz + max_al - 1) // max_al * max_al, max_al)
            off, max_al = 0, 1
            for d in rec.decls:
                sz, al = self.size_align(d.type, seen)
                if sz is None:
                    return (None, 1)
                max_al = max(max_al, al)
                off = (off + al - 1) // al * al + sz
            return ((off + max_al - 1) // max_al * max_al, max_al)
        return (None, 1)

    def struct_field_info(self, t, field_name):
        ca = self.ca
        t = self.unwrap_typedef(t)
        if isinstance(t, ca.TypeDecl):
            t = t.type
        if not isinstance(t, (ca.Struct, ca.Union)):
            return (None, None, None)
        rec = self.types.rec.get(id(t))
        if rec is None or not rec.decls:
            return (None, None, None)
        if isinstance(t, ca.Union):
            for d in rec.decls:
                if d.name == field_name:
                    sz, _ = self.size_align(d.type)
                    return (0, d.type, sz)
            return (None, None, None)
        off = 0
        for d in rec.decls:
            sz, al = self.size_align(d.type)
            if sz is None:
                return (None, None, None)
            off = (off + al - 1) // al * al
            if d.name == field_name:
                return (off, d.type, sz)
            if d.name is None:
                sub_off, sub_t, sub_sz = self.struct_field_info(d.type, field_name)
                if sub_off is not None:
                    return (off + sub_off, sub_t, sub_sz)
            off += sz
        return (None, None, None)


def extern_bounds(ast, rel, in_tree, types, main_syms, ovl_syms):
    """{(file, key): {(line, n), ...}} of extern-bounds / decl-vs-decl alias hazard sites in `rel`
    (Pass 1 complete-type OOB, Pass 2 incomplete-array negative offset, Pass 3a exact/bounded decl-vs-decl)."""
    from m2c_pycparser import c_ast
    if not rel.startswith("src/"):
        return {}
    sizer = TypeSizer(types, ast)

    extern_decls = {}
    func_protos = {}
    for d in types.externs:
        if not d.name:
            continue
        if types.is_function(d.type):
            func_protos[d.name] = d.type
            continue
        sz, _ = sizer.size_align(d.type)
        incomp = sizer.is_incomplete_array(d.type)
        prev = extern_decls.get(d.name)
        if prev is None or (prev[1] is None and sz is not None):
            extern_decls[d.name] = (d.type, sz, incomp)

    for ext in ast.ext:
        if isinstance(ext, c_ast.Decl) and ext.name and types.is_function(ext.type):
            func_protos.setdefault(ext.name, ext.type)
        elif isinstance(ext, c_ast.FuncDef) and ext.decl.name:
            func_protos.setdefault(ext.decl.name, ext.decl.type)

    out, per_line = {}, {}

    def emit(key, line):
        n = per_line[(rel, key, line)] = per_line.get((rel, key, line), -1) + 1
        out.setdefault((rel, key), set()).add((line, n))

    for ext in ast.ext:
        if not isinstance(ext, c_ast.FuncDef):
            continue
        if ext.coord is None or in_tree(ext.coord.file) != rel:
            continue

        local_vars = set()
        if ext.decl.type.args:
            for p in ext.decl.type.args.params or []:
                if isinstance(p, c_ast.Decl) and p.name:
                    local_vars.add(p.name)

        def collect_locals(node):
            if isinstance(node, c_ast.Decl) and node.name:
                local_vars.add(node.name)
            for _, c in node.children():
                collect_locals(c)

        if ext.body:
            collect_locals(ext.body)

        ptr_alias = {}

        def is_extern_id(node):
            return isinstance(node, c_ast.ID) and node.name in extern_decls and node.name not in local_vars

        def eval_ptr(node, depth=0):
            if node is None or depth > 20:
                return None
            if is_extern_id(node):
                et, esz, einc = extern_decls[node.name]
                et_u = sizer.unwrap_typedef(et)
                if isinstance(et_u, c_ast.ArrayDecl):
                    return (node.name, 0, c_ast.PtrDecl([], et_u.type), False, None, False, False)
                return None
            if isinstance(node, c_ast.ID) and node.name in ptr_alias:
                g, off, pt, dyn = ptr_alias[node.name]
                return (g, off, pt, dyn, None, False, True)
            if isinstance(node, c_ast.UnaryOp) and node.op == "&":
                res = eval_lvalue(node.expr, depth + 1)
                if res is not None:
                    g, off, lv_t, dyn, fa = res
                    et, esz, einc = extern_decls[g]
                    is_sc = sizer.is_scalar(et) and isinstance(node.expr, c_ast.ID)
                    return (g, off, c_ast.PtrDecl([], lv_t), dyn, None, is_sc, fa)
                return None
            if isinstance(node, c_ast.Cast):
                inner = eval_ptr(node.expr, depth + 1)
                if inner is None:
                    return None
                g, off, _, dyn, prev_cw, is_sc, fa = inner
                ct = sizer.unwrap_typedef(node.to_type.type)
                cw = None
                if isinstance(ct, c_ast.PtrDecl):
                    psz, _ = sizer.size_align(ct.type)
                    if psz is not None and not sizer.is_byte_or_void_ptr(ct):
                        cw = psz
                return (g, off, ct, dyn, cw, is_sc, fa)
            if isinstance(node, c_ast.BinaryOp) and node.op in ("+", "-"):
                p = eval_ptr(node.left, depth + 1)
                idx_node = node.right
                sign = 1 if node.op == "+" else -1
                if p is None and node.op == "+":
                    p = eval_ptr(node.right, depth + 1)
                    idx_node = node.left
                if p is None:
                    return None
                g, off, pt, dyn, cw, is_sc, fa = p
                elem_t = sizer.pointee_type(pt)
                esz, _ = sizer.size_align(elem_t) if elem_t is not None else (1, 1)
                if esz is None:
                    esz = 1
                k = sizer.eval_const(idx_node)
                if k is not None and off is not None:
                    return (g, off + sign * k * esz, pt, dyn, cw, is_sc, fa)
                return (g, None, pt, True, cw, is_sc, fa)
            return None

        def eval_lvalue(node, depth=0):
            if node is None or depth > 20:
                return None
            if is_extern_id(node):
                et, esz, einc = extern_decls[node.name]
                return (node.name, 0, et, False, False)
            if isinstance(node, c_ast.ArrayRef):
                p = eval_ptr(node.name, depth + 1)
                if p is None:
                    return None
                g, off, pt, dyn, cw, _, fa = p
                elem_t = sizer.pointee_type(pt)
                esz, _ = sizer.size_align(elem_t) if elem_t is not None else (None, 1)
                k = sizer.eval_const(node.subscript)
                if k is not None and off is not None and esz is not None:
                    return (g, off + k * esz, elem_t, dyn, fa)
                return (g, None, elem_t, True, fa)
            if isinstance(node, c_ast.UnaryOp) and node.op == "*":
                p = eval_ptr(node.expr, depth + 1)
                if p is None:
                    return None
                g, off, pt, dyn, cw, _, fa = p
                return (g, off, sizer.pointee_type(pt), dyn, fa)
            if isinstance(node, c_ast.StructRef):
                if node.type == ".":
                    base = eval_lvalue(node.name, depth + 1)
                else:
                    p = eval_ptr(node.name, depth + 1)
                    if p is None:
                        return None
                    g, off, pt, dyn, _, _, fa = p
                    base = (g, off, sizer.pointee_type(pt), dyn, fa)
                if base is None:
                    return None
                g, off, st, dyn, fa = base
                foff, ft, fsz = sizer.struct_field_info(st, node.field.name)
                if foff is None or off is None:
                    return (g, None, ft, True, fa)
                return (g, off + foff, ft, dyn, fa)
            return None

        def scan_aliases(node):
            if isinstance(node, c_ast.Decl) and node.name and node.init is not None:
                p = eval_ptr(node.init)
                if p is not None:
                    g, off, pt, dyn, _, _, _ = p
                    ptr_alias[node.name] = (g, off, pt, dyn)
            elif isinstance(node, c_ast.Assignment) and node.op == "=" and isinstance(node.lvalue, c_ast.ID):
                p = eval_ptr(node.rvalue)
                if p is not None and node.lvalue.name in local_vars:
                    g, off, pt, dyn, _, _, _ = p
                    ptr_alias[node.lvalue.name] = (g, off, pt, dyn)
            for _, c in node.children():
                scan_aliases(c)

        if ext.body:
            scan_aliases(ext.body)

        fn_p1, fn_p2, accesses = set(), set(), []

        def record_access(g, off, width, is_store, is_dyn, line, kind):
            addr = resolve_sym_addr(g, rel, main_syms, ovl_syms)
            if addr is None:
                return
            et, esz, einc = extern_decls[g]
            if off is not None and width is not None:
                lo = addr + off
                accesses.append((g, lo, lo + width, is_store, False, line, kind))
            elif is_dyn and esz is not None and off is None:
                accesses.append((g, addr, addr + max(esz, width or 0), is_store, True, line, kind))

        def walk_lvalue_subscripts(node):
            if node is None:
                return
            if isinstance(node, c_ast.ArrayRef):
                walk_lvalue_subscripts(node.name)
                walk_expr(node.subscript)
            elif isinstance(node, c_ast.StructRef):
                walk_lvalue_subscripts(node.name)
            elif isinstance(node, c_ast.UnaryOp) and node.op in ("*", "&"):
                walk_lvalue_subscripts(node.expr)
            elif isinstance(node, c_ast.Cast):
                walk_lvalue_subscripts(node.expr)
            elif isinstance(node, c_ast.BinaryOp) and node.op in ("+", "-"):
                if eval_ptr(node.left) is not None:
                    walk_lvalue_subscripts(node.left)
                    walk_expr(node.right)
                elif eval_ptr(node.right) is not None:
                    walk_expr(node.left)
                    walk_lvalue_subscripts(node.right)
                else:
                    walk_expr(node.left)
                    walk_expr(node.right)

        def check_ptr_hazards(node, line):
            if node is None:
                return
            if isinstance(node, c_ast.Cast):
                p = eval_ptr(node)
                if p is not None:
                    g, off, ct, dyn, cw, is_sc, fa = p
                    et, esz, einc = extern_decls[g]
                    if not einc and esz is not None and cw is not None and cw > esz:
                        fn_p1.add((line, g))
                    elif einc and not fa and off is not None and off < 0:
                        fn_p2.add((line, g))
                check_ptr_hazards(node.expr, line)
            elif isinstance(node, c_ast.BinaryOp) and node.op in ("+", "-"):
                p = eval_ptr(node)
                if p is not None:
                    g, off, pt, dyn, cw, is_sc, fa = p
                    et, esz, einc = extern_decls[g]
                    if einc and not fa and off is not None and off < 0:
                        fn_p2.add((line, g))
                    elif not einc and esz is not None:
                        if off is not None and (off < 0 or off > esz):
                            fn_p1.add((line, g))
                        elif dyn and is_sc:
                            fn_p1.add((line, g))
                check_ptr_hazards(node.left, line)
                check_ptr_hazards(node.right, line)
            elif isinstance(node, (c_ast.ArrayRef, c_ast.StructRef)):
                check_ptr_hazards(node.name, line)
            elif isinstance(node, c_ast.UnaryOp) and node.op in ("*", "&"):
                check_ptr_hazards(node.expr, line)

        def get_call_param_types(call_node):
            callee = call_node.name.name if isinstance(call_node.name, c_ast.ID) else None
            proto = None
            fn_node = call_node.name
            if isinstance(fn_node, c_ast.UnaryOp) and fn_node.op == "*":
                fn_node = fn_node.expr
            if callee:
                proto = sizer.unwrap_typedef(func_protos.get(callee))
            elif isinstance(fn_node, c_ast.Cast):
                ct = sizer.unwrap_typedef(fn_node.to_type.type)
                while isinstance(ct, c_ast.PtrDecl):
                    ct = sizer.unwrap_typedef(ct.type)
                proto = ct
            param_types = []
            if isinstance(proto, c_ast.FuncDecl) and proto.args:
                for prm in proto.args.params or []:
                    if isinstance(prm, (c_ast.Decl, c_ast.Typename)):
                        param_types.append(prm.type)
                    else:
                        param_types.append(None)
            return callee, param_types

        def walk_expr(node):
            if node is None:
                return
            line = node.coord.line if node.coord else (ext.coord.line if ext.coord else 0)

            if isinstance(node, c_ast.Assignment):
                lv = eval_lvalue(node.lvalue)
                if lv is not None:
                    g, off, vt, dyn, fa = lv
                    vsz, _ = sizer.size_align(vt) if vt is not None else (None, 1)
                    record_access(g, off, vsz, True, dyn, line, "store")
                    et, esz, einc = extern_decls[g]
                    if not einc and esz is not None:
                        if off is not None and vsz is not None and (off < 0 or off + vsz > esz):
                            fn_p1.add((line, g))
                    elif einc and not fa and off is not None and off < 0:
                        fn_p2.add((line, g))
                    check_ptr_hazards(node.lvalue, line)
                if node.op == "-=" and isinstance(node.lvalue, c_ast.ID) and node.lvalue.name in ptr_alias:
                    g, off, pt, dyn = ptr_alias[node.lvalue.name]
                    et, esz, einc = extern_decls[g]
                    if einc and off == 0:
                        fn_p2.add((line, g))
                if lv is not None:
                    walk_lvalue_subscripts(node.lvalue)
                else:
                    walk_expr(node.lvalue)
                walk_expr(node.rvalue)
                return

            if isinstance(node, c_ast.UnaryOp) and node.op in ("p++", "p--", "++", "--"):
                if isinstance(node.expr, c_ast.ID) and node.expr.name in ptr_alias and node.op in ("p--", "--"):
                    g, off, pt, dyn = ptr_alias[node.expr.name]
                    et, esz, einc = extern_decls[g]
                    if einc and off == 0:
                        fn_p2.add((line, g))
                lv = eval_lvalue(node.expr)
                if lv is not None:
                    g, off, vt, dyn, fa = lv
                    vsz, _ = sizer.size_align(vt) if vt is not None else (None, 1)
                    record_access(g, off, vsz, True, dyn, line, "store")
                    check_ptr_hazards(node.expr, line)
                    walk_lvalue_subscripts(node.expr)
                else:
                    walk_expr(node.expr)
                return

            if isinstance(node, c_ast.FuncCall):
                callee, param_types = get_call_param_types(node)
                if callee in ("ps1_from_host", "ps1_to_host"):
                    return
                args_list = node.args.exprs if node.args else []

                if callee in MEM_FUNCS:
                    dst_i, src_i, len_i = MEM_FUNCS[callee]
                    nbytes = sizer.eval_const(args_list[len_i]) if len(args_list) > len_i else None
                    for idx, is_st in ((dst_i, True), (src_i, False)):
                        if idx is None or idx >= len(args_list):
                            continue
                        p = eval_ptr(args_list[idx])
                        if p is not None:
                            g, off, pt, dyn, cw, is_sc, fa = p
                            record_access(g, off, nbytes, is_st, dyn or nbytes is None, line,
                                          "mem-store" if is_st else "mem-load")
                            et, esz, einc = extern_decls[g]
                            if not einc and esz is not None and nbytes is not None and off is not None:
                                if off < 0 or off + nbytes > esz:
                                    fn_p1.add((line, g))
                            elif einc and not fa and off is not None and off < 0:
                                fn_p2.add((line, g))
                    for a in args_list:
                        walk_expr(a)
                    return

                for i, a in enumerate(args_list):
                    p = eval_ptr(a)
                    if p is not None:
                        g, off, pt, dyn, cw, is_sc, fa = p
                        et, esz, einc = extern_decls[g]
                        param_t = param_types[i] if i < len(param_types) else None
                        param_pt = sizer.pointee_type(param_t) if param_t is not None else None
                        param_psz, _ = sizer.size_align(param_pt) if param_pt is not None else (None, 1)
                        param_is_byte_void = sizer.is_byte_or_void_ptr(param_t) if param_t is not None else False
                        param_is_const = (param_pt is not None and hasattr(param_pt, "quals")
                                          and "const" in (param_pt.quals or []))

                        reach = None
                        if callee in KNOWN_CALLEE_BYTES:
                            reach = KNOWN_CALLEE_BYTES[callee]
                        elif cw is not None:
                            reach = cw
                        elif param_psz is not None and not param_is_byte_void:
                            reach = param_psz

                        acc_w = reach if reach is not None else esz
                        record_access(g, off, acc_w, not param_is_const, dyn, line, "call-arg")

                        if not einc and esz is not None:
                            if (callee in ONE_BYTE_CALLEES and i == 1 and esz == 1
                                    and off == 0 and args_list
                                    and sizer.eval_const(args_list[0]) == 0x0E):
                                pass
                            elif reach is not None and (
                                (off is not None and off + reach > esz)
                                or (off is None and (is_sc or reach > esz))
                            ):
                                fn_p1.add((line, g))
                            elif is_sc and (param_is_byte_void or (param_pt is not None and param_psz is None)
                                            or (callee is None and param_pt is not None)):
                                fn_p1.add((line, g))
                        elif einc and not fa and off is not None and off < 0:
                            fn_p2.add((line, g))

                walk_expr(node.name)
                for a in args_list:
                    walk_expr(a)
                return

            if isinstance(node, c_ast.UnaryOp) and node.op == "&":
                check_ptr_hazards(node.expr, line)
                walk_lvalue_subscripts(node.expr)
                return

            if isinstance(node, c_ast.Cast):
                p = eval_ptr(node)
                if p is not None:
                    g, off, ct, dyn, cw, is_sc, fa = p
                    et, esz, einc = extern_decls[g]
                    if not einc and esz is not None and cw is not None and cw > esz:
                        fn_p1.add((line, g))
                    elif einc and not fa and off is not None and off < 0:
                        fn_p2.add((line, g))
                walk_expr(node.expr)
                return

            if isinstance(node, c_ast.BinaryOp) and node.op in ("+", "-"):
                p = eval_ptr(node)
                if p is not None:
                    g, off, pt, dyn, cw, is_sc, fa = p
                    et, esz, einc = extern_decls[g]
                    if einc and not fa and off is not None and off < 0:
                        fn_p2.add((line, g))
                    elif not einc and esz is not None:
                        if off is not None and (off < 0 or off > esz):
                            fn_p1.add((line, g))
                        elif dyn and is_sc:
                            fn_p1.add((line, g))
                    if eval_ptr(node.left) is not None:
                        walk_lvalue_subscripts(node.left)
                        walk_expr(node.right)
                    elif eval_ptr(node.right) is not None:
                        walk_expr(node.left)
                        walk_lvalue_subscripts(node.right)
                    else:
                        walk_expr(node.left)
                        walk_expr(node.right)
                    return

            if isinstance(node, (c_ast.ArrayRef, c_ast.StructRef)) or (isinstance(node, c_ast.UnaryOp) and node.op == "*"):
                lv = eval_lvalue(node)
                if lv is not None:
                    g, off, vt, dyn, fa = lv
                    if not sizer.is_array(vt):
                        vsz, _ = sizer.size_align(vt) if vt is not None else (None, 1)
                        record_access(g, off, vsz, False, dyn, line, "load")
                        et, esz, einc = extern_decls[g]
                        if not einc and esz is not None:
                            if off is not None and vsz is not None and (off < 0 or off + vsz > esz):
                                fn_p1.add((line, g))
                        elif einc and not fa and off is not None and off < 0:
                            fn_p2.add((line, g))
                    check_ptr_hazards(node, line)
                    walk_lvalue_subscripts(node)
                    return

            if isinstance(node, c_ast.ID) and is_extern_id(node):
                et, esz, einc = extern_decls[node.name]
                if not einc and esz is not None and sizer.is_scalar(et):
                    record_access(node.name, 0, esz, False, False, line, "load")
                return

            for _, c in node.children():
                walk_expr(c)

        if ext.body:
            walk_expr(ext.body)

        for line, g in sorted(fn_p1):
            emit(g, line)
        for line, g in sorted(fn_p2):
            emit(g, line)

        # Pass 3a: distinct extern names with exact/bounded overlapping byte ranges in one function, >=1 store/call
        by_global = {}
        for acc in accesses:
            by_global.setdefault(acc[0], []).append(acc)
        globals_in_fn = sorted(by_global)
        for i in range(len(globals_in_fn)):
            g1 = globals_in_fn[i]
            for j in range(i + 1, len(globals_in_fn)):
                g2 = globals_in_fn[j]
                best = None
                for _, lo1, hi1, st1, dyn1, ln1, k1 in by_global[g1]:
                    for _, lo2, hi2, st2, dyn2, ln2, k2 in by_global[g2]:
                        if not (st1 or st2) or max(lo1, lo2) >= min(hi1, hi2):
                            continue
                        is_d1 = k1 in ("store", "load", "mem-store", "mem-load")
                        is_d2 = k2 in ("store", "load", "mem-store", "mem-load")
                        direct_st = (st1 and is_d1) or (st2 and is_d2)
                        if direct_st and is_d1 and is_d2 and not dyn1 and not dyn2:
                            prio = 0
                        elif direct_st and is_d1 and is_d2:
                            prio = 2
                        elif direct_st:
                            prio = 1
                        else:
                            prio = 3
                        cand = (prio, min(ln1, ln2))
                        if best is None or cand[0] < best[0]:
                            best = cand
                if best is not None:
                    emit(f"{g1}+{g2}", best[1])

    return out


# --- the lint -------------------------------------------------------------------------------------------

def lint_files(root):
    """Paths for literal checks, including the launcher C++ sources and its C API header."""
    src = [p for p in sorted((root / "src").rglob("*.c")) if "logo" not in p.relative_to(root / "src").parts[:1]]
    launcher = root / "src/pc/launcher"
    return [*src, *sorted((root / "include").rglob("*.h")), *sorted(launcher.glob("*.cpp")),
            *sorted(launcher.glob("*.h"))]


def literal_sites(root, only=None):
    """{(rule, file): {key: [line, ...]}} of the `addr`/`otmask` literals (textual, comments and strings stripped)."""
    sites = {}
    for p in lint_files(root):
        rel = p.relative_to(root).as_posix()
        if only is not None and rel not in only and not rel.startswith("include/"):
            continue
        stripped = strip_text(p.read_text(errors="replace"))
        for rule, (rx, exempt) in LITERAL_RULES.items():
            if rel in exempt:
                continue
            for m in rx.finditer(stripped):
                key = "0x" + m.group(0)[2:].upper()
                sites.setdefault((rule, rel), {}).setdefault(key, []).append(line_of(stripped, m.start()))
    return sites


ACK_HEADER = """\
# PC lint acknowledgement list (tools/pc/pc_check.py, `make pc-check`; docs/PLAN.md section 2.7).
#
# The sites of the four lint rules that existed when the check was introduced, as a count per rule, file and key:
#   addr           a literal PS1 address 0x80xxxxxx / 0x1F80xxxx outside include/memmap.h (key: the literal)
#   otmask         a literal 0xFFFFFF / 0xFF000000 outside include/psyq/libgpu.h (key: the literal)
#   extern-ptr     an extern data object whose type contains a pointer, not in config/pc_native_data.yaml (key: the name)
#   extern-bounds  an extern object-bounds overrun, incomplete[] negative offset, or decl-vs-decl overlapping pair
#                  (docs/pc-port.md; key: the extern name, or "G1+G2" for a decl-vs-decl pair)
# Counts, not lines, so a function that moves does not disturb the list. The check fails when a count is HIGHER than
# listed here or a key/file not listed appears (a new site: fix it, or for an extern give it a native definition and
# list it in config/pc_native_data.yaml); a count that went DOWN is only a note (lower the list with --update).
# LOGO (src/logo/) is out of scope.
#
# The `rules:` part is generated by tools/pc/pc_check.py --update -- do not hand-edit it; rerun the tool.
"""


def load_yaml_file(path, what):
    import yaml
    try:
        data = yaml.safe_load(Path(path).read_text())
    except FileNotFoundError:
        raise SetupError(f"{what} {path} not found") from None
    except yaml.YAMLError as e:
        raise SetupError(f"{what} {path}: {e}") from None
    return data


def load_acknowledged(root):
    data = load_yaml_file(root / ACK_FILE, "list")
    rules = (data or {}).get("rules")
    if not isinstance(rules, dict) or not set(rules) <= set(RULES):
        raise SetupError(f"{ACK_FILE}: expected a `rules:` mapping with keys from {', '.join(RULES)}")
    return {(rule, f): {str(k): int(v) for k, v in keys.items()}
            for rule, files in rules.items() for f, keys in (files or {}).items()}


def load_native(root):
    data = load_yaml_file(root / NATIVE_FILE, "list") or {}
    names = data.get("externs") or {}
    if not isinstance(names, dict):
        raise SetupError(f"{NATIVE_FILE}: `externs:` must map a name to a one-line note")
    return set(names)


def write_acknowledged(root, sites):
    lines = [ACK_HEADER.rstrip("\n"), "rules:"]
    for rule in RULES:
        files = sorted(f for (r, f) in sites if r == rule)
        lines.append(f"  {rule}:" + ("" if files else " {}"))
        for f in files:
            keys = ", ".join(f"{json.dumps(k)}: {len(v)}" for k, v in sorted(sites[(rule, f)].items()))
            lines.append(f"    {f}: {{{keys}}}")
    (root / ACK_FILE).write_text("\n".join(lines) + "\n")


def compare(sites, ack, native, only=None):
    """(findings, notes, acknowledged count): findings are (file, line, text) of sites beyond the list."""
    findings, notes, acknowledged = [], [], 0
    for (rule, f), keys in sorted(sites.items()):
        for key, lines in sorted(keys.items()):
            if rule == "extern-ptr" and key in native:
                continue
            have = ack.get((rule, f), {}).get(key, 0)
            acknowledged += min(have, len(lines))
            for line in lines[have:]:
                findings.append((f, line, RULE_TEXT[rule].format(key=key) + f" [{rule}, "
                                 + ("new" if have == 0 else f"{len(lines)} sites, {have} acknowledged") + "]"))
    for (rule, f), keys in sorted(ack.items()):
        if only is not None and f not in only and not (f.startswith("include/") and rule in LITERAL_RULES):
            continue                    # a subset run has not looked at the other files (nor, for AST rules, headers)
        for key, have in sorted(keys.items()):
            got = len(sites.get((rule, f), {}).get(key, ()))
            if rule == "extern-ptr" and key in native:
                got = have
            if got < have:
                notes.append(f"note: {f}: {rule} {key}: {have} acknowledged, {got} left (lower the list: --update)")
    return sorted(findings), notes, acknowledged


# --- the compile ---------------------------------------------------------------------------------------

DIAG = re.compile(r"^(?P<file>[^\s:][^:]*):(?P<line>\d+):(?:\d+:)? (?:fatal )?(?:error|warning): (?P<msg>.*)$")


def gcc_flags(root, rel):
    """cpp flags of the unit that builds `rel`, for the host compiler (see the module docstring)."""
    import m2ctx
    try:
        name = m2ctx.unit_name_for(root, root / rel)
        flags = m2ctx.unit_compiler(name, "us", rel)["cpp"]["flags"]
    except (m2ctx.CtxError, SystemExit, KeyError, OSError) as e:
        raise SetupError(f"{rel}: no compiler settings: {e}") from None
    return host_cpp_flags(flags)


def host_cpp_flags(flags):
    """A unit's compilers.yaml cpp flags as the host compiler takes them: VERSION_US becomes VERSION_PC, DROPPED_CPP_FLAGS go
    (gcc_flags; tools/pc/configure_pc.py's game_cpp_command, which tools/fakematch.py's PC view runs)."""
    return ["-DVERSION_PC" if f == "-DVERSION_US" else f for f in flags if f not in DROPPED_CPP_FLAGS]


def gcc_flags_memo(root):
    """`flags(root, rel)`: gcc_flags(root, rel), computed once per (compiler, per-file override): the settings depend on
    nothing else, and one gcc_flags call reads and validates the YAML files (about 40 ms, 9 s over the tree). A file
    whose key cannot be found is looked up on its own (and raises SetupError as gcc_flags does)."""
    try:
        import configure, m2ctx
        names = {}
        cfg = root / "objdiff.json"
        if cfg.is_file():
            for u in json.loads(cfg.read_text())["units"]:
                names.setdefault(u.get("metadata", {}).get("source_path"), u["name"])   # m2ctx.unit_name_for: the first
        units, compilers = configure.load_units("us"), configure.load_yaml("config/compilers.yaml")
    except Exception:
        return gcc_flags
    memo = {}

    def flags(root_, rel):
        try:
            name = names.get(rel) or m2ctx.unit_name_for(root, root / rel)
            comp = units[name.split("/")[0]]["compiler"]
            key = (comp, rel if rel in (compilers["units"][comp].get("files") or {}) else None)
        except Exception:
            return gcc_flags(root_, rel)
        if key not in memo:
            memo[key] = gcc_flags(root_, rel)
        return list(memo[key])
    return flags


def bare_flags(root, rel):
    """The preprocessor flags of --lint-only: just the include path (no unit settings, so no build is needed)."""
    return ["-Iinclude"]


def run_gcc(root, args, stdin=None):
    try:
        return subprocess.run(["gcc", *args], cwd=root, capture_output=True, text=True, input=stdin)
    except FileNotFoundError:
        raise SetupError("gcc not found") from None


def compile_one(root, rel, flags):
    """[(file, line, text)] diagnostics of one file; empty when it compiles clean."""
    r = run_gcc(root, [*GCC_FLAGS, *flags, rel])
    if r.returncode == 0:
        return []
    out, seen = [], set()
    for line in r.stderr.splitlines():
        m = DIAG.match(line)
        if m:
            d = (m["file"], int(m["line"]), m["msg"])
            if d not in seen:
                seen.add(d)
                out.append(d)
    return out or [(rel, 0, f"gcc exit {r.returncode}: {(r.stderr.strip().splitlines() or ['no output'])[0]}")]


def tree_path(root, path):
    """`path` (as a linemarker spells it) relative to `root` if it is a file of ours (src/ or include/), else None."""
    rel = Path(os.path.normpath(root / path))
    try:
        rel = rel.relative_to(root)
    except ValueError:
        return None
    return rel.as_posix() if rel.parts[0] in ("src", "include") else None


def preprocess(root, rel, flags, stdin=None):
    """(the preprocessed text of one unit, the repo files it includes). The unit is the file `rel`, or the text
    `stdin` (a synthetic unit named `rel`)."""
    cmd = ["-E", *BASE_DEFS, "-DPS1_NO_GENERIC", *flags] + (["-x", "c", "-"] if stdin is not None else [rel])
    r = run_gcc(root, cmd, stdin)
    if r.returncode:
        raise SetupError(f"{rel}: the preprocessor failed: {(r.stderr.strip().splitlines() or ['no output'])[0]}")
    return r.stdout, {f for f in (tree_path(root, m) for m in MARKER.findall(r.stdout)) if f}


def parse_sites(root, rel, text, main_syms=None, ovl_syms=None):
    """[(rule, file, key, line, n)] AST lint sites (extern-ptr + extern-bounds) of one preprocessed unit,
    flattened so that a worker process can return it and the cache can hold it."""
    ast = parse_unit(text, rel)
    types = UnitTypes(ast)
    in_tree = lambda path: tree_path(root, path)
    ext = extern_pointers(ast, in_tree, types=types)
    bnds = extern_bounds(ast, rel, in_tree, types, main_syms or {}, ovl_syms or {})
    out = [("extern-ptr", f, name, line, n) for (f, name), lines in ext.items() for line, n in lines]
    out += [("extern-bounds", f, key, line, n) for (f, key), lines in bnds.items() for line, n in lines]
    return sorted(out)


# The parse is most of the check's time (about 0.25 s a unit, pure Python: threads do not run it in parallel), so a
# unit's sites are kept in build/pc_check_cache.json under a hash of its preprocessed text, this file and the parser:
# the same text gives the same sites. A miss is parsed in a process pool. No build/ directory: no cache.
CACHE_FILE = "build/pc_check_cache.json"


@functools.lru_cache(maxsize=None)
def cache_salt():
    import hashlib
    from importlib import metadata
    try:
        version = metadata.version("m2c_pycparser")
    except Exception:
        version = "?"
    return hashlib.sha256(Path(__file__).read_bytes() + version.encode()).hexdigest()


def cache_key(root, text, sym_hash=""):
    import hashlib
    h = hashlib.sha256(f"{cache_salt()}\0{root}\0{sym_hash}\0".encode())
    h.update(text.encode("utf-8", "surrogateescape"))
    return h.hexdigest()


def load_cache(root):
    try:
        data = json.loads((root / CACHE_FILE).read_text())
        return data if isinstance(data, dict) else {}
    except (OSError, ValueError):
        return {}


def save_cache(root, entries):
    path = root / CACHE_FILE
    if not path.parent.is_dir():
        return
    tmp = path.with_name(f"{path.name}.{os.getpid()}.tmp")
    try:
        tmp.write_text(json.dumps(entries, separators=(",", ":")))
        os.replace(tmp, path)                  # atomic: a concurrent run reads the old or the new file, whole
    except OSError:
        tmp.unlink(missing_ok=True)


def _norm_cached(entry):
    """Normalize a cached list of site tuples (4-tuple legacy extern-ptr or 5-tuple with rule)."""
    return [tuple(x) if len(x) == 5 else ("extern-ptr", *x) for x in entry]


def parse_all(root, units, jobs, main_syms=None, ovl_syms=None, sym_hash=""):
    """[[(rule, file, key, line, n)], ...] for [(rel, preprocessed text)], from the cache or parsed (a process pool)."""
    cached = load_cache(root) if (root / "build").is_dir() else None
    keys = [cache_key(root, text, sym_hash) for _, text in units]
    out = [cached.get(k) if cached is not None else None for k in keys]
    miss = [i for i, r in enumerate(out) if r is None]
    if len(miss) > 1 and jobs > 1:
        from concurrent.futures import ProcessPoolExecutor
        with ProcessPoolExecutor(max_workers=min(jobs, len(miss))) as pool:
            done = list(pool.map(parse_sites, [root] * len(miss), *zip(*(units[i] for i in miss)),
                                 [main_syms] * len(miss), [ovl_syms] * len(miss)))
    else:
        done = [parse_sites(root, *units[i], main_syms, ovl_syms) for i in miss]
    for i, r in zip(miss, done):
        out[i] = r
    if cached is not None and miss:
        save_cache(root, {**cached, **{k: r for k, r in zip(keys, out)}} if len(cached) < 4 * len(keys) + 64
                   else dict(zip(keys, out)))     # the cache grows by edits; past four trees' worth, keep this run's
    return [_norm_cached(r) for r in out]


def analyse(root, sources, flags_of, jobs, compile_):
    """(number of clean files, compile diagnostics, AST sites {(rule, file, key): {(line, n)}})."""
    todo = [(rel, flags_of(root, rel)) for rel in sources]

    def one(rel, flags):
        diags = compile_one(root, rel, flags) if compile_ else []
        try:
            return diags, *preprocess(root, rel, flags)
        except SetupError:
            if diags:                       # the compile error already says it (a header that does not exist)
                return diags, None, set()
            raise

    with ThreadPoolExecutor(max_workers=jobs) as pool:
        results = list(pool.map(lambda a: one(*a), todo))
    seen = set().union(*(inc for _, _, inc in results))
    units = [(rel, text) for (rel, _), (_, text, _) in zip(todo, results) if text is not None]
    # a header under include/ that no unit includes (a libgpu.h that only LOGO uses) is parsed on its own,
    # after common.h when there is one, with the first unit's flags
    flags = todo[0][1] if todo else []
    for hdr in sorted(p.relative_to(root).as_posix() for p in (root / "include").rglob("*.h")):
        if hdr not in seen:
            text = ('#if __has_include("common.h")\n#include "common.h"\n#endif\n'
                    f'#include "{hdr[len("include/"):]}"\n')
            units.append((hdr, preprocess(root, hdr, flags, text)[0]))
    main_syms, ovl_syms, sym_hash = load_symbols(root)
    sites = {}
    for found in parse_all(root, units, jobs, main_syms, ovl_syms, sym_hash):
        for rule, f, key, line, n in found:
            sites.setdefault((rule, f, key), set()).add((line, n))
    findings = [d for diags, _, _ in results for d in diags]
    return sum(1 for diags, _, _ in results if not diags), findings, sites


# --- main ----------------------------------------------------------------------------------------------

def all_sites(root, sources, flags_of, jobs, compile_, only=None):
    """(clean files, compile diagnostics, {(rule, file): {key: [line, ...]}}) of the tree."""
    clean, diags, ast_sites = analyse(root, sources, flags_of, jobs, compile_)
    sites = literal_sites(root, only)
    for (rule, f, key), lines in sorted(ast_sites.items()):
        if only is None or f in only or f.startswith("include/"):
            sites.setdefault((rule, f), {})[key] = sorted(line for line, _ in lines)
    return clean, diags, sites


def main(argv=None):
    ap = argparse.ArgumentParser(description="Compile the PC-built sources for the host and lint them.")
    ap.add_argument("files", nargs="*", help="check only these C files (default: every src/**/*.c except LOGO's)")
    ap.add_argument("-j", "--jobs", type=int, default=4, help="parallel compiles (default 4)")
    ap.add_argument("--update", action="store_true", help=f"rewrite {ACK_FILE} from the current sites")
    ap.add_argument("--root", default=str(ROOT), help="the tree to check (default: this one)")
    ap.add_argument("--lint-only", action="store_true",
                    help="skip the compile and the unit settings (-Iinclude only): needs no build")
    args = ap.parse_args(argv)
    root = Path(args.root).resolve()
    flags_of = bare_flags if args.lint_only else gcc_flags_memo(root)
    try:
        every = sorted(p.relative_to(root).as_posix() for p in (root / "src").rglob("*.c")
                       if p.relative_to(root / "src").parts[0] not in NOT_CHECKED_UNITS)
        only = None
        if args.files:
            only = {Path(f).resolve().relative_to(root).as_posix() for f in args.files}
            unknown = sorted(only - set(every))
            if unknown:
                raise SetupError(f"{unknown[0]}: not a PC-built game source (src/main/, src/ovl/)")
        sources = every if only is None else sorted(only)
        if args.update:
            if only is not None:
                raise SetupError("--update checks every file: give no C_FILE")
            native = load_native(root)
            _, _, sites = all_sites(root, sources, flags_of, max(1, args.jobs), False)
            keep = {(r, f): {n: ls for n, ls in keys.items() if not (r == "extern-ptr" and n in native)}
                    for (r, f), keys in sites.items()}
            write_acknowledged(root, {k: v for k, v in keep.items() if v})
            print(f"pc-check: wrote {ACK_FILE}")
            return 0
        clean, findings, sites = all_sites(root, sources, flags_of, max(1, args.jobs), not args.lint_only, only)
        lint_findings, notes, acknowledged = compare(sites, load_acknowledged(root), load_native(root), only)
    except SetupError as e:
        print(f"pc-check: error: {e}", file=sys.stderr)
        return 2
    except ValueError as e:                      # a C_FILE outside the tree
        print(f"pc-check: error: {e}", file=sys.stderr)
        return 2
    for f, line, text in findings + lint_findings:
        print(f"{f}:{line}: {text}" if line else f"{f}: {text}")
    for note in notes:
        print(note)
    if only is None:
        launcher_files = sorted(p.relative_to(root).as_posix() for p in (root / "src/pc/launcher").glob("*.cpp"))
        if launcher_files:
            print("pc-check: launcher addr/otmask checked; C-only compile and AST checks exclude "
                  + ", ".join(launcher_files))
    bad = len(findings) + len(lint_findings)
    if bad:
        built = ("lint only" if args.lint_only else
                 f"{clean} of {len(sources)} files compile clean, {len(findings)} compile errors")
        print(f"pc-check: FAIL: {built}, {len(lint_findings)} new lint sites ({acknowledged} acknowledged)")
        return 1
    what = "lint only (no compile)" if args.lint_only else f"{clean} files compile clean"
    print(f"pc-check: {what}, lint: {acknowledged} sites acknowledged")
    return 0


if __name__ == "__main__":
    sys.exit(main())
