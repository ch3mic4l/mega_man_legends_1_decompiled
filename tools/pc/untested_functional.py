#!/usr/bin/env python3
"""FUNCTIONAL functions and the functional test (src/pc/functest/) that covers each, or none.

The function list comes from the build's own parser, `tools/progress.py` (`preprocess`, `c_source_text`, `top_level`): every unit of
objdiff.json is run through the real cpp twice, as the matching build and with `-DNON_MATCHING`. A FUNCTIONAL function is one that is
INCLUDE_ASM in the first and C in the second and is a function symbol of the unit's expected object (its size comes from there). A
*helper* is a C definition the NON_MATCHING build has and the object does not (a `static` piece of a FUNCTIONAL body, `Bdc8_clear`); it is
listed too, with no size. The `$sp` helpers (main func_80017618/func_80017668, st14 func_8010D984/func_8010D9F8, st13 func_8010D9F8) stay
asm for good and are never listed.

Each one gets a class:
  tested    the registry (src/pc/functest/main.c) has an entry `name` or `<unit>_name` (`main_name` or `name` for main), or a reached
            fixture body names its PC symbol (`<unit>__name` for an overlay, `name` for main) or `__real_<symbol>` (a call), or a
            reached table holds it and it is no family member (a dispatch call). A function the test
            build replaces (`--wrap`, FUNCTEST_DOUBLES, FUNCTEST_OVL_DOUBLES in tools/pc/configure_pc.py) counts only by the registry,
            `__real_` or FUNCTEST_REAL_ALIAS: a plain reference reaches the wrapper or the double. Only an externally linked definition
            counts: a `static` one has internal linkage, no registry name or fixture symbol reaches it (coverage is keyed by translation
            unit and name).
  family    a family member (tools/families.py: the same masked asm) whose only fixture evidence is an entry of a reached table (an
            exercised family dispatch table: the fixture runs every overlay's copy through it). The same C as a tested member is no
            credit: that member's test runs another overlay's copy, with its own bindings (such a member stays untested, with a note).
  caller    a `static` helper with no symbol of its own in the object, called (directly or through other helpers) by a tested, family or
            caller function of its own translation unit: its caller's test runs it.
  untested  everything else.
A fixture is any .c of src/pc/functest/ except the runner and wraps (main.c, wraps.c); each is run through host cpp with the functest
build's flags (tools/pc/configure_pc.py), so a `#define` nobody expands and code under `#if 0` are gone. Its references are what is
reachable from the registered entry points (the `functest_` functions of main.c's `tests[]`): the body of a reached function, then every
function, or table (an initialised file-scope object, a dispatch table), that it names, in its own TU first, else the one TU that exports
it. An uncalled helper, an unused table, a prototype, `sizeof` and `__typeof__` refer to nothing; a name that resolves to no fixture
definition is a reference (the code under test).

Usage:
    tools/pc/untested_functional.py [--untested] [--json] [--fail-on-untested]

Prints a table (unit, file:line, name, size in bytes, class, evidence) and the counts per class; `--untested` lists only the untested ones
(largest first); `--json` prints the rows and counts as JSON. Exit 0; 1 with `--fail-on-untested` if any function is untested; 2 if the
tree cannot be read (no objdiff.json or expected objects: run `make` and `make expected`; a cpp error). Names, paths and sizes only
(docs/legal.md).
"""
import argparse
import collections
import concurrent.futures
import json
import os
import re
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(HERE.parent))
sys.path.insert(0, str(HERE))

import progress  # noqa: E402

FUNCTEST_DIR = "src/pc/functest"
NOT_FIXTURES = {"main.c", "wraps.c", "wraps.h", "functest.h"}
CLASSES = ("tested", "family", "caller", "untested")
# the `$sp` helpers: asm for good (user 2026-10-30), never converted, never listed
SP_HELPERS = {("main", "func_80017618"), ("main", "func_80017668"), ("st14", "func_8010D984"), ("st14", "func_8010D9F8"),
              ("st13", "func_8010D9F8")}
REGISTRY_RE = re.compile(r'\{\s*"([^"]+)"\s*,\s*functest_\w+\s*\}')
COMMENT_RE = re.compile(r"/\*.*?\*/|//[^\n]*", re.S)
STRING_RE = re.compile(r'"(?:[^"\\\n]|\\.)*"|\'(?:[^\'\\\n]|\\.)*\'')
IDENT_RE = re.compile(r"\b[A-Za-z_]\w*\b")
STATIC_RE = re.compile(r"\bstatic\b")


# --- the fixtures --------------------------------------------------------------------------------

UNEVALUATED_RE = re.compile(r"\b(?:sizeof|_Alignof|__alignof__|typeof|__typeof__|__typeof|__builtin_types_compatible_p|"
                            r"__builtin_offsetof|_Static_assert)\s*\(")
MEMBER_RE = re.compile(r"(?:\.|->)\s*[A-Za-z_]\w*")
ENTRY_RE = re.compile(r"\{\s*\"[^\"]+\"\s*,\s*(functest_\w+)\s*\}")
C_WORDS = frozenset("auto break case char const continue default do double else enum extern float for goto if inline int long register "
                    "restrict return short signed sizeof static struct switch typedef union unsigned void volatile while _Bool "
                    "__attribute__ __extension__ __inline__ __restrict __asm__ asm __volatile__ __builtin_va_list".split())


def fixture_flags():
    """The functest build's compiler flags (tools/pc/configure_pc.py: `rt_flags` of the non-sanitized build, then the functest objects' own),
    with the fixture directory on the include path."""
    import configure_pc as c
    return c.PC_FLAGS + c.OWN_WARN + c.RUNTIME_INCLUDES + ["-mcmodel=medium", "-fno-dse", f"-I{FUNCTEST_DIR}"]


def fixture_preprocess(root, rel, flags=None, cc="gcc"):
    """The host cpp output of fixture `rel` (relative to `root`) under the functest flags; ScanError on a cpp error."""
    import subprocess
    cmd = [cc, "-E", *(fixture_flags() if flags is None else flags), rel]
    p = subprocess.run(cmd, cwd=root, capture_output=True, text=True)
    if p.returncode:
        raise progress.ScanError(f"cpp of {rel} failed: {p.stderr.strip()[:400]}")
    return p.stdout


def project_text(cpp_output):
    """The part of cpp output that comes from the tree's own files (relative paths: the fixture, its headers, include/, src/); the
    system headers (absolute paths, `<built-in>`) and the `#` lines are left out."""
    out, keep = [], True
    for line in cpp_output.split("\n"):
        if line.startswith("#"):
            m = progress.LINEMARKER_RE.match(line)
            if m:
                f = m.group(1)
                keep = not f.startswith(("/", "<"))
            continue
        if keep:
            out.append(line)
    return "\n".join(out)


def _skip_group(text, i, open_ch, close_ch):
    """The index just past the group that opens at text[i] (strings already blanked)."""
    depth = 0
    for j in range(i, len(text)):
        if text[j] == open_ch:
            depth += 1
        elif text[j] == close_ch:
            depth -= 1
            if depth == 0:
                return j + 1
    return len(text)


def strip_unevaluated(text):
    """`text` without the operands of sizeof/typeof/__builtin_types_compatible_p/_Static_assert... (they name a function without
    running it) and without member names (`.f`, `->f`: a field, not a symbol)."""
    out, i = [], 0
    for m in UNEVALUATED_RE.finditer(text):
        if m.start() < i:
            continue
        out.append(text[i:m.start()])
        i = _skip_group(text, m.end() - 1, "(", ")")
        out.append(" ")
    out.append(text[i:])
    return MEMBER_RE.sub(" ", "".join(out))


def _header_name(header):
    """The name a function definition's header declares (the identifier before its last parenthesised group), else None."""
    h = re.sub(r"\b(?:__attribute__|__asm__|asm)\s*$", "", header.rstrip())
    while True:                                   # drop trailing attributes / asm labels
        m = re.search(r"\b(?:__attribute__|__asm__|asm)\s*\(", h)
        if not m:
            break
        end = _skip_group(h, m.end() - 1, "(", ")")
        if h[end:].strip():
            break
        h = h[:m.start()].rstrip()
    if not h.endswith(")"):
        return None
    depth = 0
    for j in range(len(h) - 1, -1, -1):
        if h[j] == ")":
            depth += 1
        elif h[j] == "(":
            depth -= 1
            if depth == 0:
                m = re.search(r"([A-Za-z_]\w*)\s*$", h[:j])
                return m.group(1) if m else None
    return None


def _decl_name(decl):
    """The name an object declarator declares: `(*name)` of a function pointer, else the last identifier outside brackets and
    attributes."""
    m = re.search(r"\(\s*\*\s*(?:const\s+)?([A-Za-z_]\w*)", decl)
    if m:
        return m.group(1)
    d = re.sub(r"\[[^\]]*\]", " ", decl)
    d = re.sub(r"\b__attribute__\s*\(\(.*?\)\)", " ", d, flags=re.S)
    names = re.findall(r"[A-Za-z_]\w*", d)
    return names[-1] if names else None


def file_scope(code):
    """{name: (static, [(kind, text)])} of the file-scope definitions of preprocessed `code` (strings blanked): kind "function" with its
    body, or "object" with its initialiser. Declarations without a body or initialiser define nothing."""
    defs = {}

    def add(kind, name, header, text):
        if name:
            static = re.search(r"\bstatic\b", header) is not None
            old = defs.get(name)
            defs[name] = (static if old is None else old[0] and static, (old[1] if old else []) + [(kind, text)])

    stmt_start, i, n = 0, 0, len(code)
    while i < n:
        ch = code[i]
        if ch == "(":
            i = _skip_group(code, i, "(", ")")
            continue
        if ch == ";":
            stmt = code[stmt_start:i]
            eq = _top_eq(stmt)
            if eq >= 0:
                add("object", _decl_name(stmt[:eq]), stmt[:eq], stmt[eq + 1:])
            stmt_start = i = i + 1
            continue
        if ch == "{":
            end = _skip_group(code, i, "{", "}")
            stmt = code[stmt_start:i]
            eq = _top_eq(stmt)
            if eq >= 0:                           # an initialiser: runs to the `;` (a later declarator's text joins it)
                j = end
                while j < n and code[j] != ";":
                    j = _skip_group(code, j, "(", ")") if code[j] == "(" else (_skip_group(code, j, "{", "}") if code[j] == "{" else j + 1)
                add("object", _decl_name(stmt[:eq]), stmt[:eq], code[eq + stmt_start + 1:j])
                stmt_start = i = j + 1
                continue
            name = _header_name(stmt)
            if name:                              # a function definition
                add("function", name, stmt, code[i + 1:end - 1])
                stmt_start = i = end
                continue
            i = end                               # a struct/union/enum body: part of the declaration that goes on
            continue
        i += 1
    return defs


def _top_eq(stmt):
    """The index of the first `=` of `stmt` outside parentheses and brackets, else -1."""
    depth = 0
    for j, ch in enumerate(stmt):
        if ch in "([{":
            depth += 1
        elif ch in ")]}":
            depth -= 1
        elif ch == "=" and depth == 0 and stmt[j + 1:j + 2] != "=" and stmt[j - 1:j] not in ("!", "<", ">", "="):
            return j
    return -1


def fixture_defs(cpp_output):
    """file_scope of a fixture's own code: comments are gone after cpp, strings and character constants are blanked."""
    return file_scope(STRING_RE.sub('""', project_text(cpp_output)))


def fixture_entries(main_text):
    """The entry points the runner calls: the `functest_*` functions of the `tests[]` entries of main.c."""
    return set(ENTRY_RE.findall(COMMENT_RE.sub(" ", main_text)))


def reached_refs(tus, entries):
    """{path: {name: via}} for the names reached code refers to and no fixture defines, from `tus` ({path: file_scope defs}); `via`
    is "" when a reached function body names it, else the reached table (initialised object) that holds it.

    The walk starts at every entry function its translation unit defines and follows the names that reached code (a body, an
    initialiser) uses, outside sizeof/typeof operands and member names: a name defined in the same unit (a static or local helper, a
    table) is walked into; a name another fixture defines with external linkage, and only one does, is walked into in that unit; any
    other name is a reference out of the fixtures (a production symbol, `__real_` or an alias), kept for its path. Code no entry
    reaches (an uncalled helper, an unused table, a macro never expanded, `#if 0`) refers to nothing."""
    exported = collections.defaultdict(list)
    for path, defs in tus.items():
        for name, (static, _) in defs.items():
            if not static:
                exported[name].append(path)
    refs = {path: {} for path in tus}
    seen = set()
    work = [(path, e) for path, defs in tus.items() for e in sorted(entries) if e in defs]
    while work:
        path, name = work.pop()
        if (path, name) in seen:
            continue
        seen.add((path, name))
        defs = tus[path]
        for kind, text in defs[name][1]:
            via = "" if kind == "function" else name
            for ident in IDENT_RE.findall(strip_unevaluated(text)):
                if ident in C_WORDS:
                    continue
                if ident in defs:
                    work.append((path, ident))
                elif len(exported.get(ident, ())) == 1:
                    work.append((exported[ident][0], ident))
                elif ident not in exported and refs[path].get(ident) != "":
                    refs[path][ident] = via
    return refs


def load_fixtures(root, jobs=None, flags=None, cc="gcc"):
    """{relative path: {name: via}} (`reached_refs`) for every fixture translation unit (src/pc/functest/*.c but the runner and
    the wraps), preprocessed with the functest build's flags and walked from the registered entry points of main.c."""
    root = Path(root)
    d = root / FUNCTEST_DIR
    paths = [f"{FUNCTEST_DIR}/{p.name}" for p in sorted(d.glob("*.c")) if p.name not in NOT_FIXTURES]
    entries = fixture_entries((d / "main.c").read_text(errors="replace"))
    jobs = jobs or min(16, os.cpu_count() or 4)
    with concurrent.futures.ThreadPoolExecutor(jobs) as pool:
        tus = dict(zip(paths, pool.map(lambda rel: fixture_defs(fixture_preprocess(root, rel, flags, cc)), paths)))
    return reached_refs(tus, entries)


def registry_names(text):
    return set(REGISTRY_RE.findall(text))


def registry_targets(names, links):
    """{(unit, function): registry name} from registry names: `<unit>_name` (longest unit first), `main_name` or a bare name (main);
    a `_dbl` suffix is dropped. A name may stand for several readings: all are kept (one that names no function is harmless)."""
    out = {}
    order = sorted(links, key=len, reverse=True)
    for reg in names:
        base = reg[:-4] if reg.endswith("_dbl") else reg
        out.setdefault(("main", base), reg)
        for link in order:
            if base.startswith(link + "_") and len(base) > len(link) + 1:
                out.setdefault((link, base[len(link) + 1:]), reg)
                break
    return out


def pc_symbol(unit, name):
    return name if unit == "main" else f"{unit}__{name}"


def replaced_symbols():
    """(PC symbols the functional-test build wraps or replaces by a double, FUNCTEST_REAL_ALIAS), from tools/pc/configure_pc.py."""
    import configure_pc as c
    syms = set()
    for lst in (c.FUNCTEST_FIXED_WRAPS, c.FUNCTEST_GEN_WRAPS, c.FUNCTEST_HIT_WRAPS, c.FUNCTEST_FX_WRAPS):
        syms.update(lst)
    syms.update(entry[1] for entry in c.FUNCTEST_DOUBLES)
    for ovl, names in c.FUNCTEST_OVL_DOUBLES:
        syms.update(pc_symbol(ovl, n) for n in names)
    return syms, dict(c.FUNCTEST_REAL_ALIAS)


# --- the functions of a unit ---------------------------------------------------------------------

def def_line(root, files, name, fallback_file):
    """`path:line` of the column-0 definition of `name` in `files`, else of its INCLUDE_ASM line, else the file alone."""
    head = re.compile(r"^[A-Za-z_][^;{}=\n]*\b" + re.escape(name) + r"\s*\([^;{]*(?:\{|$)")
    asm = re.compile(r"^\s*INCLUDE_ASM\([^)]*\b" + re.escape(name) + r"\s*\)")
    found_asm = None
    for f in files:
        try:
            lines = (Path(root) / f).read_text(errors="replace").split("\n")
        except OSError:
            continue
        for n, line in enumerate(lines, 1):
            if head.match(line):
                return f"{f}:{n}"
            if found_asm is None and asm.match(line):
                found_asm = f"{f}:{n}"
    return found_asm or fallback_file


def is_static(header, name):
    """Is `static` the storage class of the definition whose header is `header`?"""
    m = re.search(r"\b" + re.escape(name) + r"\s*\(", header)
    return STATIC_RE.search(progress.specifiers(header, m.start() if m else len(header))) is not None


def scan_unit(root, unit, flags=None):
    """{unit, tu, records, defs, static_defs} for one objdiff unit (`tu` is its source: one translation unit). A record: {unit, file, name,
    size (None for a helper), static, helper, body}. `defs` holds every NON_MATCHING C definition {name: body} (the callers of a helper),
    `static_defs` the names of the static ones."""
    root = Path(root)
    link = unit["name"].split("/")[0]
    if flags is None:
        flags = progress.unit_cpp_flags(unit["name"], unit["source"])
    syms = progress.object_functions(root / unit["target"])
    plain_bodies = {}                            # (a `static inline` helper is in no list of top_level, only in its bodies)
    plain_c, plain_asm = progress.top_level(progress.c_source_text(progress.preprocess(unit["source"], flags, root)), plain_bodies)
    nm_out = progress.preprocess(unit["source"], flags, root, ["-DNON_MATCHING"])
    bodies = {}
    nm_c, _ = progress.top_level(progress.c_source_text(nm_out), bodies)
    files = [unit["source"]]
    for m in progress.LINEMARKER_RE.finditer(nm_out):
        f = m.group(1)
        if f.endswith(".c") and f not in files and not f.startswith("<"):
            files.append(f)
    plain = set(plain_c) | set(plain_asm) | set(plain_bodies)
    recs = []
    for name in sorted(bodies):
        header, body = bodies[name]
        if (link, name) in SP_HELPERS:
            continue
        if name in plain_asm and name in syms:
            helper = False                       # an original: asm in the matching build, C here
        elif name not in plain and name not in syms:
            helper = True                        # a piece of the NON_MATCHING C only
        else:
            continue                             # MATCHING, or a helper the matching build shares
        recs.append({"unit": link, "name": name, "size": None if helper else syms[name], "helper": helper,
                     "static": is_static(header, name),
                     "body": body, "where": None, "_files": files, "_source": unit["source"]})
    return {"unit": link, "tu": unit["source"], "records": recs, "defs": {n: b for n, (_, b) in bodies.items()},
            "static_defs": {n for n, (h, _) in bodies.items() if is_static(h, n)}}


# --- the classes ---------------------------------------------------------------------------------

def classify(units, registry, fixtures, families=(), replaced=frozenset(), real_alias=None, links=None):
    """Sets `class` and `evidence` on every record of `units` ([{unit, tu, records, defs, static_defs}], from `scan_unit`) and returns
    the records.

    `registry`: registry names; `fixtures`: {path: {name: via}} (`load_fixtures`: via "" for a call from a reached body, else the reached
    table that holds it; a plain set of names counts as calls); `families`: iterables of (unit, name); `replaced`: PC symbols the test
    build wraps or doubles; `real_alias`: {symbol: alias that reaches the real one}."""
    real_alias = real_alias or {}
    links = set(links or ()) | {u["unit"] for u in units}
    reg = registry_targets(registry, links)
    fam_of = {}
    for fam in families:
        members = [tuple(m) for m in fam]
        for m in members:
            if len(members) > 1:
                fam_of.setdefault(m, members)
    by_ident = collections.defaultdict(list)
    for path, idents in fixtures.items():
        for ident, via in (idents.items() if isinstance(idents, dict) else ((i, "") for i in idents)):
            by_ident[ident].append((path, via))

    def tested(unit, name):
        """(class, evidence) or None: `tested` by the registry or a call from a reached fixture body; an entry of a reached table only
        is `family` for a family member (an exercised family dispatch table), else `tested` (a dispatch call)."""
        if (unit, name) in reg:
            return "tested", f"registry {reg[(unit, name)]}"
        sym = pc_symbol(unit, name)
        refs = [f"__real_{sym}"] + ([real_alias[sym]] if sym in real_alias else [])
        if sym not in replaced:
            refs.append(sym)
        table = None
        for ref in refs:
            tag = " (__real_)" if ref.startswith("__real_") else ""
            for path, via in sorted(by_ident.get(ref, ()), key=lambda pv: (pv[1] != "", pv)):
                if not via:
                    return "tested", path + tag
                table = table or (f"{path} (table {via}){tag}")
        if table:
            return ("family" if (unit, name) in fam_of else "tested"), table
        return None

    # keyed by (translation unit, name): a static has internal linkage, so no registry name or fixture symbol reaches it; it is
    # covered only through the callers of its own TU (below)
    recs, tested_c, tested_sym = [], {}, {}       # tested_sym: {(unit, name): evidence} of the externally linked ones
    for u in units:
        tu = u.get("tu", u["unit"])
        statics = u.get("static_defs")
        if statics is None:
            statics = {r["name"] for r in u["records"] if r["static"]}
        for r in u["records"]:
            recs.append((tu, r))
        for name in u["defs"]:                    # every NON_MATCHING C definition: the possible callers of a helper
            t = None if name in statics else tested(u["unit"], name)
            if t:
                tested_c[(tu, name)] = tested_sym[(u["unit"], name)] = t
    for tu, r in recs:
        r["class"], r["evidence"] = tested_c.get((tu, r["name"]), (None, None))
    recs = [r for _, r in recs]

    # family: no credit for the same C alone (another overlay's copy has its own bindings): a member is covered only when a fixture
    # calls it (above); an uncovered one says which member is
    note = {}                                     # why an untested one is: a covered family member, a helper nobody calls
    for r in recs:
        key = (r["unit"], r["name"])
        if r["class"] or key not in fam_of:
            continue
        other = next((m for m in fam_of[key] if m != key and m in tested_sym), None)
        if other:
            note[id(r)] = f"family {other[0]} {other[1]} is {tested_sym[other][0]}, but no fixture calls this member"

    # caller: a static helper of a covered definition, to a fixed point
    for u in units:
        tu = u.get("tu", u["unit"])
        covered = {name for name in u["defs"] if (tu, name) in tested_c}
        covered |= {r["name"] for r in u["records"] if r["class"]}
        helpers = [r for r in u["records"] if not r["class"] and r["static"] and r["helper"]]
        users = {r["name"]: sorted(n for n, body in u["defs"].items()
                                   if n != r["name"] and re.search(r"\b" + re.escape(r["name"]) + r"\b", body)) for r in helpers}
        changed = True
        while changed:
            changed = False
            for r in helpers:
                caller = next((n for n in users[r["name"]] if n in covered), None)
                if not r["class"] and caller:
                    r["class"], r["evidence"] = "caller", f"called by {caller}"
                    covered.add(r["name"])
                    changed = True
        for r in helpers:
            if not r["class"]:
                note[id(r)] = f"called by {', '.join(users[r['name']])} (untested)" if users[r["name"]] else "not called"
    for r in recs:
        if not r["class"]:
            r["class"], r["evidence"] = "untested", note.get(id(r), "")
    return recs


# --- the tree ------------------------------------------------------------------------------------

def tree_families(root):
    """[[(unit, name), ...]] from tools/families.py (in process; the expected objects and the extracted asm must be there)."""
    import dupes
    import families
    blobs, _ = dupes.gather_blobs("us")
    funcs = dupes.build_functions(blobs)
    fams = families.build_families(funcs, families.scan_sources(Path(root)), Path(root), names=families.unit_names(Path(root)))
    return [[(m["unit"], m["name"]) for m in fam["members"]] for fam in fams]


def scan_tree(root, jobs=None):
    root = Path(root)
    if not (root / "objdiff.json").exists():
        raise progress.ScanError(f"{root / 'objdiff.json'} is missing (run `make`)")
    units = progress.load_units(root)
    for u in units:
        if not (root / u["target"]).exists():
            raise progress.ScanError(f"{u['target']} is missing (run `make expected`)")
    jobs = jobs or min(16, os.cpu_count() or 4)
    with concurrent.futures.ThreadPoolExecutor(jobs) as pool:
        return list(pool.map(lambda u: scan_unit(root, u), units)), sorted({u["name"].split("/")[0] for u in units})


def run(root):
    scanned, links = scan_tree(root)
    replaced, alias = replaced_symbols()
    registry = registry_names((Path(root) / FUNCTEST_DIR / "main.c").read_text())
    recs = classify(scanned, registry, load_fixtures(root), tree_families(root), replaced, alias, links)
    for r in recs:
        r["where"] = def_line(root, r.pop("_files"), r["name"], r.pop("_source"))
        del r["body"]
    return recs


def counts(recs):
    c = collections.Counter(r["class"] for r in recs)
    return {k: c.get(k, 0) for k in CLASSES}


def table(recs):
    rows = [("unit", "file:line", "name", "size", "class", "evidence")]
    rows += [(r["unit"], r["where"], r["name"], "-" if r["size"] is None else str(r["size"]), r["class"], r["evidence"]) for r in recs]
    widths = [max(len(row[i]) for row in rows) for i in range(5)]
    return "\n".join("  ".join(v.ljust(w) for v, w in zip(row[:5], widths)) + "  " + row[5] for row in rows)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--untested", action="store_true", help="list only the untested functions, largest first")
    ap.add_argument("--json", action="store_true", help="print the rows and counts as JSON")
    ap.add_argument("--fail-on-untested", action="store_true", help="exit 1 if any function is untested")
    args = ap.parse_args(argv)
    os.chdir(ROOT)                                # configure's config/ paths are relative to the project root
    try:
        recs = run(ROOT)
    except (progress.ScanError, OSError) as e:
        print(f"untested_functional: {e}", file=sys.stderr)
        return 2
    n = counts(recs)
    if args.untested:
        recs = sorted((r for r in recs if r["class"] == "untested"), key=lambda r: (-(r["size"] or 0), r["unit"], r["name"]))
    else:
        recs = sorted(recs, key=lambda r: (r["unit"], r["where"] or "", r["name"]))
    if args.json:
        print(json.dumps({"counts": n, "functions": recs}, indent=1))
    else:
        print(table(recs))
        print(" ".join(f"{k} {v}" for k, v in n.items()) + f" (total {sum(n.values())})")
    return 1 if args.fail_on_untested and n["untested"] else 0


if __name__ == "__main__":
    sys.exit(main())
