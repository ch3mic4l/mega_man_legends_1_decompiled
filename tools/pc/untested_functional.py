#!/usr/bin/env python3
"""FUNCTIONAL functions and the functional test (src/pc/functest/) that covers each, or none.

The function list comes from the build's own parser, `tools/progress.py` (`preprocess`, `c_source_text`, `top_level`): every unit of
objdiff.json is run through the real cpp twice, as the matching build and with `-DNON_MATCHING`. A FUNCTIONAL function is one that is
INCLUDE_ASM in the first and C in the second and is a function symbol of the unit's expected object (its size comes from there). A
*helper* is a C definition the NON_MATCHING build has and the object does not (a `static` piece of a FUNCTIONAL body, `Bdc8_clear`); it is
listed too, with no size. The `$sp` helpers (main func_80017618/func_80017668, st14 func_8010D984/func_8010D9F8, st13 func_8010D9F8) stay
asm for good and are never listed.

Each one gets a class:
  tested    the registry (src/pc/functest/main.c) has an entry `name` or `<unit>_name` (`main_name` or `name` for main), or a fixture's
            code refers to its PC symbol (`<unit>__name` for an overlay, `name` for main) or to `__real_<symbol>`. A function the test
            build replaces (`--wrap`, FUNCTEST_DOUBLES, FUNCTEST_OVL_DOUBLES in tools/pc/configure_pc.py) counts only by the registry,
            `__real_` or FUNCTEST_REAL_ALIAS: a plain reference reaches the wrapper or the double.
  family    a member of its family (tools/families.py: the same masked asm) is tested and has the same NON_MATCHING C, after cpp, with
            whitespace collapsed and `func_`/`D_`/`jtbl_` addresses taken by position: the test of that member runs this code.
  caller    a `static` helper with no symbol of its own in the object, called (directly or through other helpers) by a tested, family or
            caller function of its unit: its caller's test runs it.
  untested  everything else.
A fixture is any .c/.h of src/pc/functest/ except the runner and wraps (main.c, wraps.c, wraps.h, functest.h); its code is its function
bodies, initialisers and `#define`s, comments and strings left out (a prototype or extern alone tests nothing).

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
ADDR_RE = re.compile(r"\b(?:func|D|jtbl)_[0-9A-Fa-f]{8}\b")
STATIC_RE = re.compile(r"\bstatic\b")


# --- the fixtures --------------------------------------------------------------------------------

def fixture_code(text):
    """The code of a fixture that can reach a function: the text inside braces (bodies, initialisers) and the `#define` lines (with their
    continuations), comments and strings removed. File-scope prototypes and externs are left out."""
    text = STRING_RE.sub('""', COMMENT_RE.sub(" ", text))
    out, defines, depth = [], [], 0
    lines = text.split("\n")
    i = 0
    while i < len(lines):
        line = lines[i]
        if line.lstrip().startswith("#"):
            block = [line]
            while block[-1].endswith("\\") and i + 1 < len(lines):
                i += 1
                block.append(lines[i])
            if line.lstrip()[1:].lstrip().startswith("define"):
                defines.append(" ".join(block))
            i += 1
            continue
        for ch in line:
            if ch == "{":
                depth += 1
            elif ch == "}":
                depth = max(depth - 1, 0)
            elif depth > 0:
                out.append(ch)
                continue
            out.append(" ")
        out.append("\n")
        i += 1
    return "".join(out) + "\n" + "\n".join(defines)


def load_fixtures(root):
    """{relative path: set of identifiers in its code} for every fixture."""
    d = Path(root) / FUNCTEST_DIR
    out = {}
    for p in sorted(d.glob("*.[ch]")):
        if p.name in NOT_FIXTURES:
            continue
        out[f"{FUNCTEST_DIR}/{p.name}"] = set(IDENT_RE.findall(fixture_code(p.read_text(errors="replace"))))
    return out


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

def norm_body(body):
    return " ".join(body.split())


def shape_body(body):
    """The body with every `func_`/`D_`/`jtbl_` address replaced by its position of first use (a family copy names other addresses)."""
    idx = {}
    return ADDR_RE.sub(lambda m: f"@{idx.setdefault(m.group(0), len(idx))}", norm_body(body))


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
    """{unit, records} for one objdiff unit. A record: {unit, file, name, size (None for a helper), static, helper, body}. `defs` holds every
    NON_MATCHING C definition {name: body} (the callers of a helper)."""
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
    return {"unit": link, "records": recs, "defs": {n: b for n, (_, b) in bodies.items()}}


# --- the classes ---------------------------------------------------------------------------------

def classify(units, registry, fixtures, families=(), replaced=frozenset(), real_alias=None, links=None):
    """Sets `class` and `evidence` on every record of `units` ([{unit, records, defs}], from `scan_unit`) and returns the records.

    `registry`: registry names; `fixtures`: {path: identifiers}; `families`: iterables of (unit, name); `replaced`: PC symbols the test
    build wraps or doubles; `real_alias`: {symbol: alias that reaches the real one}."""
    real_alias = real_alias or {}
    links = set(links or ()) | {u["unit"] for u in units}
    reg = registry_targets(registry, links)
    by_ident = collections.defaultdict(list)
    for path, idents in fixtures.items():
        for ident in idents:
            by_ident[ident].append(path)

    def tested(unit, name):
        if (unit, name) in reg:
            return f"registry {reg[(unit, name)]}"
        sym = pc_symbol(unit, name)
        refs = [f"__real_{sym}"] + ([real_alias[sym]] if sym in real_alias else [])
        if sym not in replaced:
            refs.append(sym)
        for ref in refs:
            if by_ident.get(ref):
                return by_ident[ref][0] + (" (__real_)" if ref.startswith("__real_") else "")
        return None

    recs, by_key, tested_c = [], {}, {}
    for u in units:
        for r in u["records"]:
            recs.append(r)
            by_key[(r["unit"], r["name"])] = r
        for name in u["defs"]:                    # every NON_MATCHING C definition: the possible callers of a helper
            t = tested(u["unit"], name)
            if t:
                tested_c[(u["unit"], name)] = t
    for r in recs:
        t = tested_c.get((r["unit"], r["name"]))
        r["class"], r["evidence"] = ("tested", t) if t else (None, None)

    # family: a tested member with the same C
    fam_of = {}
    for fam in families:
        members = [tuple(m) for m in fam]
        for m in members:
            fam_of.setdefault(m, members)
    bodies = {}
    for u in units:
        for name, body in u["defs"].items():
            bodies[(u["unit"], name)] = body
    note = {}                                     # why an untested one is: a tested family member with other C, a helper nobody calls
    for r in recs:
        if r["class"]:
            continue
        key = (r["unit"], r["name"])
        mine = bodies.get(key)
        for other in fam_of.get(key, ()):
            if other == key or other not in tested_c or other not in bodies:
                continue
            theirs = bodies[other]
            if norm_body(theirs) == norm_body(mine) or shape_body(theirs) == shape_body(mine):
                r["class"], r["evidence"] = "family", f"same C as {other[0]} {other[1]} ({tested_c[other]})"
                break
            note.setdefault(id(r), f"family {other[0]} {other[1]} is tested, but its C differs")

    # caller: a static helper of a covered definition, to a fixed point
    for u in units:
        covered = {name for name in u["defs"] if (u["unit"], name) in tested_c}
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
