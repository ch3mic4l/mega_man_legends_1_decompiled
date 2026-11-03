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
   key (`addr`/`otmask`: the literal; `extern-ptr`: the declared name), so a line that moves does not matter;
   a count that is higher or a key that is not listed is a finding, a count that fell is a note (lower the list
   with --update).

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
RULES = (*LITERAL_RULES, "extern-ptr")
RULE_TEXT = {
    "addr": "literal PS1 address {key}: use MEMMAP_PTR / SCRATCHPAD / a named object (include/memmap.h)",
    "otmask": "OT-link mask literal {key}: use the libgpu macros (include/psyq/libgpu.h)",
    "extern-ptr": "extern '{key}' has a type that contains a pointer: define it natively "
                  "(config/pc_native_data.yaml) or use a u32 field (C1)",
}


class SetupError(Exception):
    """Environment or usage error (exit status 2)."""


# --- stripping comments and strings --------------------------------------------------------------------

def strip_text(text):
    """`text` with comments and string/character literals blanked (newlines kept, so a line number stays)."""
    out, i, n = [], 0, len(text)

    def blank(s):
        return "".join(c if c == "\n" else " " for c in s)

    while i < n:
        two = text[i:i + 2]
        if two == "/*":
            j = text.find("*/", i + 2)
            j = n if j < 0 else j + 2
            out.append(blank(text[i:j]))
            i = j
        elif two == "//":
            j = i
            while j < n and not (text[j] == "\n" and text[j - 1] != "\\"):
                j += 1
            out.append(blank(text[i:j]))
            i = j
        elif text[i] in "\"'":
            quote, j = text[i], i + 1
            while j < n and text[j] != quote and text[j] != "\n":
                j += 2 if text[j] == "\\" else 1
            j = min(j + 1, n)
            out.append(blank(text[i:j]))
            i = j
        else:
            out.append(text[i])
            i += 1
    return "".join(out)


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


def extern_pointers(ast, in_tree):
    """{(file, name): {(line, n), ...}} of the `extern` data objects of the unit `ast` whose type contains a pointer
    (the n-th such declaration of that name on that line: a declaration's identity, so a repeated one counts, the
    same one seen through several units does not); `in_tree(path)` maps a linemarker path to a repo-relative one,
    or None for a file that is not ours."""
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


# --- the lint -------------------------------------------------------------------------------------------

def lint_files(root):
    """Repo-relative paths of the files the lint reads: src/**/*.c (LOGO's is out of scope) and include/**/*.h."""
    src = [p for p in sorted((root / "src").rglob("*.c")) if "logo" not in p.relative_to(root / "src").parts[:1]]
    return [*src, *sorted((root / "include").rglob("*.h"))]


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
# The sites of the three lint rules that existed when the check was introduced, as a count per rule, file and key:
#   addr        a literal PS1 address 0x80xxxxxx / 0x1F80xxxx outside include/memmap.h (key: the literal)
#   otmask      a literal 0xFFFFFF / 0xFF000000 outside include/psyq/libgpu.h (key: the literal)
#   extern-ptr  an extern data object whose type contains a pointer, not in config/pc_native_data.yaml (key: the name)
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
        if only is not None and f not in only and not (f.startswith("include/") and rule != "extern-ptr"):
            continue                    # a subset run has not looked at the other files (nor, for extern-ptr, headers)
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
    return ["-DVERSION_PC" if f == "-DVERSION_US" else f for f in flags if f not in DROPPED_CPP_FLAGS]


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


def unit_externs(root, rel, flags, stdin=None):
    """(extern pointer sites of one unit as {(file, name): {(line, n)}}, the repo files it includes). The unit is the
    file `rel`, or the text `stdin` (a synthetic unit named `rel`)."""
    cmd = ["-E", *BASE_DEFS, "-DPS1_NO_GENERIC", *flags] + (["-x", "c", "-"] if stdin is not None else [rel])
    r = run_gcc(root, cmd, stdin)
    if r.returncode:
        raise SetupError(f"{rel}: the preprocessor failed: {(r.stderr.strip().splitlines() or ['no output'])[0]}")
    seen = {f for f in (tree_path(root, m) for m in MARKER.findall(r.stdout)) if f}
    ast = parse_unit(r.stdout, rel)
    return extern_pointers(ast, lambda path: tree_path(root, path)), seen


def analyse(root, sources, flags_of, jobs, compile_):
    """(number of clean files, compile diagnostics, extern-ptr sites {(file, name): {(line, n)}})."""
    todo = [(rel, flags_of(root, rel)) for rel in sources]

    def one(rel, flags):
        diags = compile_one(root, rel, flags) if compile_ else []
        try:
            return diags, *unit_externs(root, rel, flags)
        except SetupError:
            if diags:                       # the compile error already says it (a header that does not exist)
                return diags, {}, set()
            raise

    with ThreadPoolExecutor(max_workers=jobs) as pool:
        results = list(pool.map(lambda a: one(*a), todo))
    sites, seen = {}, set()
    for _, ext, inc in results:
        seen |= inc
        for k, lines in ext.items():
            sites.setdefault(k, set()).update(lines)
    # a header under include/ that no unit includes (a libgpu.h that only LOGO uses) is parsed on its own,
    # after common.h when there is one, with the first unit's flags
    flags = todo[0][1] if todo else []
    for hdr in sorted(p.relative_to(root).as_posix() for p in (root / "include").rglob("*.h")):
        if hdr not in seen:
            text = ('#if __has_include("common.h")\n#include "common.h"\n#endif\n'
                    f'#include "{hdr[len("include/"):]}"\n')
            for k, lines in unit_externs(root, hdr, flags, text)[0].items():
                sites.setdefault(k, set()).update(lines)
    findings = [d for diags, _, _ in results for d in diags]
    return sum(1 for diags, _, _ in results if not diags), findings, sites


# --- main ----------------------------------------------------------------------------------------------

def all_sites(root, sources, flags_of, jobs, compile_, only=None):
    """(clean files, compile diagnostics, {(rule, file): {key: [line, ...]}}) of the tree."""
    clean, diags, ext = analyse(root, sources, flags_of, jobs, compile_)
    sites = literal_sites(root, only)
    for (f, name), lines in sorted(ext.items()):
        if only is None or f in only or f.startswith("include/"):
            sites.setdefault(("extern-ptr", f), {})[name] = sorted(line for line, _ in lines)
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
    flags_of = bare_flags if args.lint_only else gcc_flags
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
