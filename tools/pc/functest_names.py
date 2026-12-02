#!/usr/bin/env python3
"""The names pc_functest links by must be live functions of the unit they name (`make pc-check`; m7-renamelint1).

    .venv/bin/python tools/pc/functest_names.py [--root DIR]

`make pc-check` does not build `pc_functest`, so a name a rename left behind in its link lists or its sources used to fail only at the
farm's tip test, hours later (m7-shlname1: tools/rename.py left old overlay names in the `("unit", [...])` tuples). This check reads the
lists and sources as text (no build) and fails with every stale name and its file:line:
  - `tools/pc/configure_pc.py` (parsed, never imported): `FUNCTEST_DOUBLES` `(source, symbol, ...)`: the symbol has a C body in that source;
    `FUNCTEST_OVL_DOUBLES` `(overlay id, [names])`: each name has a C body in `src/ovl/<id>/` (an INCLUDE_ASM line is not one: the PC
    build expands it to nothing, and the doubles are weakened `.text.<name>` sections; so for the keys of `FUNCTEST_REAL_ALIAS`); the wrap lists `FUNCTEST_*_WRAPS` and the
    keys of `FUNCTEST_REAL_ALIAS` (C only): `<id>__<name>` is a function of `src/ovl/<id>/`, any other name a function of `src/main`, `src/logo`
    or `src/pc` (the PC runtime's libraries: `SsInit`, `VSync`).
  - `src/pc/functest/main.c`'s registry `{"name", functest_X}` (a row may span lines): `functest_X` has a C body in a translation unit
    of `src/pc/functest/` (itself, or a template name the unit binds with `#define NAME functest_X` before `#include "walker424.h"`;
    a prototype or a call is no body), and `name` names a live function of its unit (`<id>_<f>` in src/ovl/<id>, `main_`/`logo_`,
    a bare main/logo name, or an address the symbol lists resolve to a name the unit defines), unless it is listed in
    `config/functest_descriptive.txt` (tests of several functions; a listed name must be registered and must not be live).
  - every `<id>__<name>` identifier in `src/pc/functest/` (an overlay function as ovl_link names it, also inside `__real_` / `__wrap_`):
    `name` is a function of `src/ovl/<id>/`, or the tests define `<id>__<name>` themselves (a stand-in in wraps.c).
"A function of a unit" is a definition in its C (both arms of `#ifdef NON_MATCHING` count, comments do not), an `INCLUDE_ASM` line or
the entry a `PS1_ENTRY_ALIAS` line names ([M42], include/entryalias.h: a second entry inside another function, still a symbol a test wraps)
(an asm function keeps its `func_` name: tools/rename.py refuses to rename it). Listed with `--verbose`, not failed: a registered
test still named for the address of a function renamed since (`st05_func_8010A9EC`, which tools/pc/functest_select.py resolves
through the symbol list), and plain main names in the test sources (a stale one is any C compile error, not a link list).
Exit 0 clean, 1 findings, 2 usage error.
"""
import argparse
import ast
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(Path(__file__).resolve().parent))
from functest_select import defined_names, production_dirs, renamed  # noqa: E402

CONFIGURE = "tools/pc/configure_pc.py"
FUNCTEST = "src/pc/functest"
REGISTRY = FUNCTEST + "/main.c"
SOURCE_EXT = (".c", ".h", ".inc")
WRAP_LISTS = ("FUNCTEST_FIXED_WRAPS", "FUNCTEST_GEN_WRAPS", "FUNCTEST_HIT_WRAPS", "FUNCTEST_FX_WRAPS")
COMMENT = re.compile(r"""/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\\n])*"|'(?:\\.|[^'\\\n])*'""", re.S)
INCLUDE_ASM = re.compile(r"INCLUDE_ASM\(\s*\"[^\"]*\"\s*,\s*([A-Za-z_]\w*)\s*\)")
# a dual entry ([M42], include/entryalias.h): the alias is a function of its file with a native body on PC (a stop or a forwarder)
ENTRY_ALIAS = re.compile(r"^[ \t]*PS1_ENTRY_ALIAS\(\s*([A-Za-z_]\w*)\s*,", re.M)
REG_ROW = re.compile(r"\{\s*\"([^\"]+)\"\s*,\s*([A-Za-z_]\w*)\s*\}")
# an old-style definition `s32 f(a, b) u8 *a; s32 b; {` (main Actor_probe_player_direction): an identifier list, then parameter declarations, then the body
KR_DEF = re.compile(r"^[A-Za-z_][\w \t\*]*[ \t\*]([A-Za-z_]\w*)[ \t]*\(\s*[A-Za-z_]\w*(?:\s*,\s*[A-Za-z_]\w*)*\s*\)\s*(?:[^;{}()#]+;\s*)+\{", re.M)
TEST_FN = re.compile(r"\bfunctest_\w+")


def strip_comments(text, keep_strings=False):
    """C text without comments (newlines kept, so line numbers stay); string contents blanked unless `keep_strings`."""
    def mask(m):
        t = m.group(0)
        if t.startswith("/*"):
            return "\n" * t.count("\n")
        if t.startswith("//"):
            return ""
        return t if keep_strings else t[0] + " " * (len(t) - 2) + t[-1]
    return COMMENT.sub(mask, text)


class Tree:
    """The functions each source directory defines (definitions and INCLUDE_ASM names), read once."""

    def __init__(self, root):
        self.root = Path(root)
        self._dirs, self._files = {}, {}
        self.overlays = sorted(p.name for p in (self.root / "src/ovl").iterdir() if p.is_dir()) if (self.root / "src/ovl").is_dir() else []

    def _read(self, rel):
        if rel not in self._files:
            p = self.root / rel
            c_names, asm_names = set(), set()
            if p.is_file():
                raw = p.read_text(errors="replace")
                code = strip_comments(raw)
                c_names = defined_names(code) | set(KR_DEF.findall(code)) | set(ENTRY_ALIAS.findall(code))
                asm_names = set(INCLUDE_ASM.findall(strip_comments(raw, keep_strings=True)))
            self._files[rel] = (c_names, asm_names)
        return self._files[rel]

    def file_names(self, rel, c_only=False):
        """The functions `rel` defines: C definitions and INCLUDE_ASM names, or with `c_only` the C definitions alone (the PC build
        expands INCLUDE_ASM to nothing, so a double or an alias input needs a C body: m7-lintharden1)."""
        c_names, asm_names = self._read(rel)
        return c_names if c_only else c_names | asm_names

    def dir_names(self, d, c_only=False):
        key = (d, c_only)
        if key not in self._dirs:
            names = set()
            base = self.root / d
            if base.is_dir():
                for p in sorted(base.rglob("*")):
                    if p.is_file() and p.suffix in SOURCE_EXT:
                        names |= self.file_names(p.relative_to(self.root).as_posix(), c_only)
            self._dirs[key] = names
        return self._dirs[key]

    def global_names(self):
        return self.dir_names("src/main") | self.dir_names("src/logo") | self.dir_names("src/pc")

    def global_c_names(self):
        return self.dir_names("src/main", True) | self.dir_names("src/logo", True) | self.dir_names("src/pc", True)

    def split_overlay(self, name):
        """(overlay id, function) for `<id>__<name>` with a real overlay id, else (None, name)."""
        if "__" in name:
            oid, rest = name.split("__", 1)
            if oid in self.overlays and rest:
                return oid, rest
        return None, name


def _strings(node):
    return [c for c in ast.walk(node) if isinstance(c, ast.Constant) and isinstance(c.value, str)]


def check_configure(tree, findings):
    rel = CONFIGURE
    path = tree.root / rel
    if not path.is_file():
        return
    mod = ast.parse(path.read_text())
    lists = {}
    for n in mod.body:
        if isinstance(n, ast.Assign) and len(n.targets) == 1 and isinstance(n.targets[0], ast.Name):
            lists[n.targets[0].id] = n.value

    def wrap_name(c, what, c_only=False):
        oid, name = tree.split_overlay(re.sub(r"^__(?:real|wrap)_", "", c.value))
        if oid is not None:
            if name not in tree.dir_names(f"src/ovl/{oid}", c_only):
                findings.append(f"{rel}:{c.lineno}: {what} `{c.value}`: no {'C body of ' if c_only else 'function '}`{name}` in src/ovl/{oid}/")
        elif name not in (tree.global_c_names() if c_only else tree.global_names()):
            findings.append(f"{rel}:{c.lineno}: {what} `{c.value}`: no such {'C body' if c_only else 'function'} in src/main, src/logo or src/pc")

    for entry in getattr(lists.get("FUNCTEST_DOUBLES"), "elts", []):
        if not (isinstance(entry, ast.Tuple) and len(entry.elts) >= 2 and all(isinstance(e, ast.Constant) for e in entry.elts[:2])):
            findings.append(f"{rel}:{entry.lineno}: FUNCTEST_DOUBLES entry is not a (source, symbol, ...) tuple of literals")
            continue
        src, sym = entry.elts[0], entry.elts[1]
        if not (tree.root / src.value).is_file():
            findings.append(f"{rel}:{src.lineno}: FUNCTEST_DOUBLES `{src.value}`: no such file")
        elif sym.value not in tree.file_names(src.value, c_only=True):
            asm = " (only an INCLUDE_ASM line, which the PC build expands to nothing)" if sym.value in tree.file_names(src.value) else ""
            findings.append(f"{rel}:{sym.lineno}: FUNCTEST_DOUBLES `{sym.value}`: no C body in {src.value}{asm}")
    for entry in getattr(lists.get("FUNCTEST_OVL_DOUBLES"), "elts", []):
        if not (isinstance(entry, ast.Tuple) and len(entry.elts) == 2 and isinstance(entry.elts[0], ast.Constant)):
            findings.append(f"{rel}:{entry.lineno}: FUNCTEST_OVL_DOUBLES entry is not an (overlay id, [names]) tuple")
            continue
        oid = entry.elts[0].value
        if oid not in tree.overlays:
            findings.append(f"{rel}:{entry.elts[0].lineno}: FUNCTEST_OVL_DOUBLES `{oid}`: no directory src/ovl/{oid}")
            continue
        for c in _strings(entry.elts[1]):
            if c.value not in tree.dir_names(f"src/ovl/{oid}", c_only=True):
                asm = " (only an INCLUDE_ASM line)" if c.value in tree.dir_names(f"src/ovl/{oid}") else ""
                findings.append(f"{rel}:{c.lineno}: FUNCTEST_OVL_DOUBLES ({oid}) `{c.value}`: no C body of `{c.value}` in src/ovl/{oid}/{asm}")
    for name in WRAP_LISTS:
        for c in _strings(lists[name]) if name in lists else []:
            wrap_name(c, name)
    alias = lists.get("FUNCTEST_REAL_ALIAS")
    for k in getattr(alias, "keys", []):
        if isinstance(k, ast.Constant) and isinstance(k.value, str):
            wrap_name(k, "FUNCTEST_REAL_ALIAS", c_only=True)   # the alias is objcopy'd onto the double's `.text.<name>` section


LOCAL_INCLUDE = re.compile(r'^[ \t]*#[ \t]*include[ \t]*"([^"]+)"', re.M)
OBJ_DEFINE = re.compile(r"^[ \t]*#[ \t]*define[ \t]+([A-Za-z_]\w*)[ \t]+(functest_\w+)[ \t]*$", re.M)
DESCRIPTIVE = "config/functest_descriptive.txt"


def unit_tests(tree, rel, seen=None):
    """The `functest_*` functions the test source `rel` defines with a body, its `#include "..."` files of FUNCTEST/ followed
    (m7-lintharden1): a definition is a C definition of `functest_X` itself, or of a template name the unit binds to it with
    `#define NAME functest_X` (`#define WK_ENTRY functest_st03_Stg_route_turn_advance` + `#include "walker424.h"`, whose `void WK_ENTRY(void) {`
    is the body). A bare `functest_X` token (a prototype, a call) is no definition."""
    seen = set() if seen is None else seen
    if rel in seen:
        return set(), {}
    seen.add(rel)
    p = tree.root / rel
    if not p.is_file():
        return set(), {}
    code = strip_comments(p.read_text(errors="replace"), keep_strings=True)   # the include names are strings
    defs = set(tree.file_names(rel, c_only=True))
    binds = dict(OBJ_DEFINE.findall(code))
    for inc in LOCAL_INCLUDE.findall(code):
        sub = (p.parent / inc).resolve()
        try:
            sub_rel = sub.relative_to(tree.root.resolve()).as_posix()
        except ValueError:
            continue
        d, b = unit_tests(tree, sub_rel, seen)
        defs |= d
        binds = {**b, **binds}
    return defs | {binds[m] for m in defs if m in binds}, binds


def descriptive_tests(tree, findings):
    """Registered tests named for no single function (`fntwins`, `card_pack`), listed one per line in config/functest_descriptive.txt
    (`name  # what it covers`): only these may skip the live-target check."""
    path = tree.root / DESCRIPTIVE
    out = {}
    if path.is_file():
        for n, line in enumerate(path.read_text().split("\n"), 1):
            name = line.split("#", 1)[0].strip()
            if name:
                out[name] = n
    return out


def check_functest(tree, findings, notes):
    base = tree.root / FUNCTEST
    if not base.is_dir():
        return
    own = tree.dir_names(FUNCTEST)
    ids = "|".join(re.escape(o) for o in sorted(tree.overlays, key=len, reverse=True))
    ovl_ref = re.compile(r"(?<![A-Za-z0-9])(" + ids + r")__([A-Za-z_]\w*)") if ids else None
    defined = set()
    for p in sorted(base.rglob("*")):
        if not (p.is_file() and p.suffix in SOURCE_EXT):
            continue
        rel = p.relative_to(tree.root).as_posix()
        if p.suffix == ".c":
            defined |= unit_tests(tree, rel)[0]
        if ovl_ref is None:
            continue
        for n, line in enumerate(strip_comments(p.read_text(errors="replace")).split("\n"), 1):
            for m in ovl_ref.finditer(line):
                oid, name = m.group(1), m.group(2)
                if name in tree.dir_names(f"src/ovl/{oid}") or f"{oid}__{name}" in own:
                    continue
                findings.append(f"{rel}:{n}: `{oid}__{name}`: no function `{name}` in src/ovl/{oid}/ and no `{oid}__{name}` in {FUNCTEST}/")
    reg = tree.root / REGISTRY
    if not reg.is_file():
        return
    descriptive = descriptive_tests(tree, findings)
    registered = set()
    cache = {}
    text = strip_comments(reg.read_text(errors="replace"), keep_strings=True)
    for m in REG_ROW.finditer(text):      # a row may span lines: matched on the whole text, located by its offsets
        test, fn = m.group(1), m.group(2)
        n = text.count("\n", 0, m.start(1)) + 1
        nf = text.count("\n", 0, m.start(2)) + 1
        registered.add(test)
        if fn not in defined:
            findings.append(f"{REGISTRY}:{nf}: registered `{test}` calls `{fn}`, which no C file of {FUNCTEST}/ defines with a body")
        cands = production_dirs(test, tree.overlays)
        live = any(f in tree.dir_names(d) for f, dirs in cands for d in dirs)
        if test in descriptive:
            if live:
                findings.append(f"{DESCRIPTIVE}:{descriptive[test]}: `{test}` is listed as descriptive but names a live function: remove it")
            continue
        if live:
            continue
        moved = [(r, dirs) for f, dirs in cands for r in renamed(tree.root, f, dirs, cache)]
        alive = [r for r, dirs in moved if any(r in tree.dir_names(d) for d in dirs)]
        if alive:
            notes.append(f"{REGISTRY}:{n}: test `{test}` keeps the address name of `{alive[0]}`")
        elif moved:
            findings.append(f"{REGISTRY}:{n}: test `{test}`: its address resolves to `{moved[0][0]}`, which {moved[0][1][0]}/ does not define")
        else:
            findings.append(f"{REGISTRY}:{n}: test `{test}` names no live function (no {', '.join(f'`{f}` in {d}/' for f, dirs in cands for d in dirs)}); "
                            f"rename it or list it in {DESCRIPTIVE}")
    for name, ln in sorted(descriptive.items()):
        if name not in registered:
            findings.append(f"{DESCRIPTIVE}:{ln}: `{name}` is not a registered test")


def run(root, verbose=False, out=sys.stdout):
    tree = Tree(root)
    findings, notes = [], []
    check_configure(tree, findings)
    check_functest(tree, findings, notes)
    for f in findings:
        print(f, file=out)
    if verbose:
        for nline in notes:
            print("note: " + nline, file=out)
    print(f"functest_names: {len(findings)} stale name(s)" + (f", {len(notes)} address-named test(s) of renamed functions (not checked)" if notes else ""),
          file=out)
    return 1 if findings else 0


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--root", default=str(ROOT))
    ap.add_argument("--verbose", action="store_true", help="also list the address-named tests of renamed functions")
    a = ap.parse_args(argv)
    if not Path(a.root).is_dir():
        print(f"functest_names: no directory {a.root}", file=sys.stderr)
        return 2
    return run(a.root, a.verbose)


if __name__ == "__main__":
    sys.exit(main())
