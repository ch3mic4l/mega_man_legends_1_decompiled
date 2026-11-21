#!/usr/bin/env python3
"""The names pc_functest links by must be live functions of the unit they name (`make pc-check`; m7-renamelint1).

    .venv/bin/python tools/pc/functest_names.py [--root DIR]

`make pc-check` does not build `pc_functest`, so a name a rename left behind in its link lists or its sources used to fail only at the
farm's tip test, hours later (m7-shlname1: tools/rename.py left old overlay names in the `("unit", [...])` tuples). This check reads the
lists and sources as text (no build) and fails with every stale name and its file:line:
  - `tools/pc/configure_pc.py` (parsed, never imported): `FUNCTEST_DOUBLES` `(source, symbol, ...)`: the symbol is defined in that source;
    `FUNCTEST_OVL_DOUBLES` `(overlay id, [names])`: each name is defined in `src/ovl/<id>/`; the wrap lists `FUNCTEST_*_WRAPS` and the
    keys of `FUNCTEST_REAL_ALIAS`: `<id>__<name>` is a function of `src/ovl/<id>/`, any other name a function of `src/main`, `src/logo`
    or `src/pc` (the PC runtime's libraries: `SsInit`, `VSync`).
  - `src/pc/functest/main.c`'s registry `{"name", functest_X}`: `functest_X` is defined in `src/pc/functest/`.
  - every `<id>__<name>` identifier in `src/pc/functest/` (an overlay function as ovl_link names it, also inside `__real_` / `__wrap_`):
    `name` is a function of `src/ovl/<id>/`, or the tests define `<id>__<name>` themselves (a stand-in in wraps.c).
"A function of a unit" is a definition in its C (both arms of `#ifdef NON_MATCHING` count, comments do not) or an `INCLUDE_ASM` line
(an asm function keeps its `func_` name: tools/rename.py refuses to rename it). Not checked (listed with `--verbose`): a registered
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
REG_ROW = re.compile(r"\{\s*\"([^\"]+)\"\s*,\s*([A-Za-z_]\w*)\s*\}")
# an old-style definition `s32 f(a, b) u8 *a; s32 b; {` (main func_80030628): an identifier list, then parameter declarations, then the body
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

    def file_names(self, rel):
        if rel not in self._files:
            p = self.root / rel
            names = set()
            if p.is_file():
                raw = p.read_text(errors="replace")
                code = strip_comments(raw)
                names = defined_names(code) | set(KR_DEF.findall(code)) | set(INCLUDE_ASM.findall(strip_comments(raw, keep_strings=True)))
            self._files[rel] = names
        return self._files[rel]

    def dir_names(self, d):
        if d not in self._dirs:
            names = set()
            base = self.root / d
            if base.is_dir():
                for p in sorted(base.rglob("*")):
                    if p.is_file() and p.suffix in SOURCE_EXT:
                        names |= self.file_names(p.relative_to(self.root).as_posix())
            self._dirs[d] = names
        return self._dirs[d]

    def global_names(self):
        return self.dir_names("src/main") | self.dir_names("src/logo") | self.dir_names("src/pc")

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

    def wrap_name(c, what):
        oid, name = tree.split_overlay(re.sub(r"^__(?:real|wrap)_", "", c.value))
        if oid is not None:
            if name not in tree.dir_names(f"src/ovl/{oid}"):
                findings.append(f"{rel}:{c.lineno}: {what} `{c.value}`: no function `{name}` in src/ovl/{oid}/")
        elif name not in tree.global_names():
            findings.append(f"{rel}:{c.lineno}: {what} `{c.value}`: no such function in src/main, src/logo or src/pc")

    for entry in getattr(lists.get("FUNCTEST_DOUBLES"), "elts", []):
        if not (isinstance(entry, ast.Tuple) and len(entry.elts) >= 2 and all(isinstance(e, ast.Constant) for e in entry.elts[:2])):
            findings.append(f"{rel}:{entry.lineno}: FUNCTEST_DOUBLES entry is not a (source, symbol, ...) tuple of literals")
            continue
        src, sym = entry.elts[0], entry.elts[1]
        if not (tree.root / src.value).is_file():
            findings.append(f"{rel}:{src.lineno}: FUNCTEST_DOUBLES `{src.value}`: no such file")
        elif sym.value not in tree.file_names(src.value):
            findings.append(f"{rel}:{sym.lineno}: FUNCTEST_DOUBLES `{sym.value}`: not defined in {src.value}")
    for entry in getattr(lists.get("FUNCTEST_OVL_DOUBLES"), "elts", []):
        if not (isinstance(entry, ast.Tuple) and len(entry.elts) == 2 and isinstance(entry.elts[0], ast.Constant)):
            findings.append(f"{rel}:{entry.lineno}: FUNCTEST_OVL_DOUBLES entry is not an (overlay id, [names]) tuple")
            continue
        oid = entry.elts[0].value
        if oid not in tree.overlays:
            findings.append(f"{rel}:{entry.elts[0].lineno}: FUNCTEST_OVL_DOUBLES `{oid}`: no directory src/ovl/{oid}")
            continue
        for c in _strings(entry.elts[1]):
            if c.value not in tree.dir_names(f"src/ovl/{oid}"):
                findings.append(f"{rel}:{c.lineno}: FUNCTEST_OVL_DOUBLES ({oid}) `{c.value}`: no function `{c.value}` in src/ovl/{oid}/")
    for name in WRAP_LISTS:
        for c in _strings(lists[name]) if name in lists else []:
            wrap_name(c, name)
    alias = lists.get("FUNCTEST_REAL_ALIAS")
    for k in getattr(alias, "keys", []):
        if isinstance(k, ast.Constant) and isinstance(k.value, str):
            wrap_name(k, "FUNCTEST_REAL_ALIAS")


def check_functest(tree, findings, notes):
    base = tree.root / FUNCTEST
    if not base.is_dir():
        return
    own = tree.dir_names(FUNCTEST)
    # a test body named through a macro (`#define MODEL_WALK_TEST functest_func_80024BAC` before a shared template): any `functest_X`
    # token in a test source other than the registry and its header counts as the test's definition
    by_macro = set()
    ids = "|".join(re.escape(o) for o in sorted(tree.overlays, key=len, reverse=True))
    ovl_ref = re.compile(r"(?<![A-Za-z0-9])(" + ids + r")__([A-Za-z_]\w*)") if ids else None
    for p in sorted(base.rglob("*")):
        if not (p.is_file() and p.suffix in SOURCE_EXT) or ovl_ref is None:
            continue
        rel = p.relative_to(tree.root).as_posix()
        if rel not in (REGISTRY, FUNCTEST + "/functest.h"):
            by_macro |= set(TEST_FN.findall(strip_comments(p.read_text(errors="replace"))))
        for n, line in enumerate(strip_comments(p.read_text(errors="replace")).split("\n"), 1):
            for m in ovl_ref.finditer(line):
                oid, name = m.group(1), m.group(2)
                if name in tree.dir_names(f"src/ovl/{oid}") or f"{oid}__{name}" in own:
                    continue
                findings.append(f"{rel}:{n}: `{oid}__{name}`: no function `{name}` in src/ovl/{oid}/ and no `{oid}__{name}` in {FUNCTEST}/")
    reg = tree.root / REGISTRY
    if not reg.is_file():
        return
    cache = {}
    for n, line in enumerate(strip_comments(reg.read_text(errors="replace"), keep_strings=True).split("\n"), 1):
        for m in REG_ROW.finditer(line):
            test, fn = m.group(1), m.group(2)
            if fn not in own and fn not in by_macro:
                findings.append(f"{REGISTRY}:{n}: registered `{test}` calls `{fn}`, which no file of {FUNCTEST}/ defines")
            cands = production_dirs(test, tree.overlays)
            if any(f in tree.dir_names(d) for f, dirs in cands for d in dirs):
                continue
            moved = [r for f, dirs in cands for r in renamed(tree.root, f, dirs, cache)]
            if moved:
                notes.append(f"{REGISTRY}:{n}: test `{test}` keeps the address name of `{moved[0]}`")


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
