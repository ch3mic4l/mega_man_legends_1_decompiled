#!/usr/bin/env python3
"""The FAKEMATCH tier: byte-identical C that keeps one marked style device (user ruling 2026-11-16).

    .venv/bin/python tools/fakematch.py [--list] [PATH...]
    .venv/bin/python tools/fakematch.py --check [--range BASE [--head HEAD]] [PATH...]

Tiers: ASM -> FUNCTIONAL -> FAKEMATCH -> MATCHING. A FUNCTIONAL body that already builds byte-identical through a refused
device that is only a matter of style may become plain C on the PS1 side, with a marker directly above the definition:

    /* FAKEMATCH(<class>[, <class>...]): <one line: what the device is, and the ruling date that refused it> */

The body is unchanged apart from the removed `#ifdef NON_MATCHING` / `INCLUDE_ASM` wrapper, and the function keeps its
registered functest. `tools/progress.py` counts it as FAKEMATCH (apart from MATCHING); `tools/devicelint.py` accepts the
findings of the named classes in it and still flags everything else; an excluded (UB) class is never accepted.

`--list` prints one line per marker (file:line, function, classes). `--check` checks every marker of the files (default
src/main, src/ovl, src/logo): a known class, no excluded class, a definition right below it, and a one-line text. It also checks
that the marked function's body holds no excluded UB-class form (a cast word read or store over narrower fields: D14's +0x15C casts, D16's
cast stores and the `cast-read` reads, found by tools/devicelint.py's own walk, `source_ub_sites`; the record layouts come from the working
tree's include/, with --range from the --head revision's include/). It also checks the functest rule: every marked function needs a row in `src/pc/functest/main.c`'s registry (`name`, `<unit>_name` or `main_name`);
without a range, the working tree's markers against the working tree's registry. With `--range BASE [--head HEAD]` (HEAD by
default), every marked function of the HEAD tree against HEAD's registry (a row lost since BASE is named as lost). Stdlib only. Exit 0
clean, 1 findings, 2 usage error.
"""
import argparse
import os
import re
import subprocess
import sys
import tempfile

# class: (what it is, the devicelint rule ids a marker of this class accepts)
ALLOWED = {
    "D7": ("a one-use pointer, or a pointer held across calls (D7, refused 2026-10-26 / 11-02; R2 scope 11-11)", {"D7"}),
    "countdown-row": ("the countdown row pointer formed before rand() and read after it (refused 2026-11-07)", {"D7"}),
    "frame-pad": ("a frame-sibling pad local (refused 2026-11-01 / 11-07 outside one same-file sibling)", {"D5", "D6"}),
    "reload-block": ("a `do { } while (0)` reload boundary (refused 2026-11-03)", {"D1"}),
    "carry-temp": ("a carry temp across an unrelated store (refused 2026-11-02)", {"D15"}),
    "parked-const": ("a constant parked in a local (refused 2026-11-01)", {"D4"}),
    "F354": ("the F354 early table pointer (refused 2026-11-03)", {"D13"}),
    "addr-across-call": ("a global's or record's address held across a call (refused 2026-11-02 / 11-09)", {"D7"}),
    "volatile": ("a forcing `volatile` (refused 2026-11-03)", {"D3"}),
}
# Never a FAKEMATCH: forms a ruling calls UB. These stay FUNCTIONAL.
EXCLUDED = {
    "D14": "a cast word store or read at StgRec +0x15C",
    "D16": "a cast word store over narrower fields",
    "cast-read": "a cast word read over halfwords",
    "f15C-union": "the StgRec +0x15C union",
    "scalar-extern": "a scalar extern for an array object",
    "unset-local": "a read of a never-assigned local",
    "bound-overrun": "an index past an array bound",
    "unprototyped-args": "extra arguments through an unprototyped declaration",
    "narrow-param": "a parameter narrower than the callers pass",
}
# The devicelint rules an excluded class stands for: a marker never accepts these.
EXCLUDED_RULES = {"D14", "D16"}

MARKER_RE = re.compile(r"^[ \t]*/\*[ \t]*FAKEMATCH\(([^)]*)\)[ \t]*:(.*?)\*/[ \t]*$", re.M)
LOOSE_RE = re.compile(r"\bFAKEMATCH\b")
HEADER_NAME_RE = re.compile(r"(\w+)\s*\([^{};]*\)\s*$")
SOURCE_DIRS = ("src/main", "src/ovl", "src/logo")


def parse_classes(text):
    return [c.strip() for c in text.split(",") if c.strip()]


def markers(text):
    """[(line, function or None, [classes], one-line text)] of every FAKEMATCH marker of a C file's text. The function is the
    definition that starts on the first non-blank line after the marker (None when that is no definition)."""
    out = []
    for m in MARKER_RE.finditer(text):
        line = text.count("\n", 0, m.start()) + 1
        rest = text[m.end():]
        stripped = rest.lstrip()
        brace = stripped.find("{")
        semi = stripped.find(";")
        name = None
        if brace >= 0 and (semi < 0 or brace < semi) and not stripped.startswith(("/*", "#")):
            h = HEADER_NAME_RE.search(stripped[:brace])
            if h:
                name = h.group(1)
        out.append((line, name, parse_classes(m.group(1)), m.group(2).strip()))
    return out


def marked(text):
    """{function: [classes]} of the markers of a C file's text that stand above a definition."""
    return {name: classes for _, name, classes, _ in markers(text) if name}


def accepted_rules(classes):
    """The devicelint rule ids a marker with these classes accepts (excluded rules never)."""
    ids = set()
    for c in classes:
        if c in ALLOWED:
            ids |= ALLOWED[c][1]
    return ids - EXCLUDED_RULES


def marker_problems(text):
    """[(line, message)] for the markers of a file's text: unknown or excluded classes, no definition below, an empty text,
    and a FAKEMATCH comment not in the marker form."""
    out = []
    spans = set()
    for line, name, classes, note in markers(text):
        spans.add(line)
        if not classes:
            out.append((line, "FAKEMATCH marker names no device class"))
        for c in classes:
            if c in EXCLUDED:
                out.append((line, f"FAKEMATCH({c}): an excluded class ({EXCLUDED[c]}, UB): the function stays FUNCTIONAL"))
            elif c not in ALLOWED:
                out.append((line, f"FAKEMATCH({c}): unknown device class (allowed: {', '.join(ALLOWED)})"))
        if name is None:
            out.append((line, "FAKEMATCH marker is not directly above a function definition"))
        if not note:
            out.append((line, "FAKEMATCH marker has no text (what the device is, and the ruling date)"))
    for m in re.finditer(r"/\*.*?\*/", text, re.S):
        if LOOSE_RE.search(m.group(0)):
            line = text.count("\n", 0, m.start()) + 1
            if line not in spans and not re.search(r"`[^`]*FAKEMATCH[^`]*`", m.group(0)):
                out.append((line, "a FAKEMATCH comment not in the marker form `/* FAKEMATCH(<class>): <text> */` on its own line"))
    return out


def registry_names(text):
    """The names of the functest registry rows (`{"name", fn}` in src/pc/functest/main.c's tests[])."""
    return set(re.findall(r'^\s*\{\s*"([^"]+)"\s*,', text, re.M))


def unit_of(path):
    """The functest unit prefix of a source path: the overlay directory (`st05`), or None for main and logo."""
    m = re.match(r"(?:\./)?src/ovl/([^/]+)/", path)
    return m.group(1) if m else None


def has_row(names, path, func):
    u = unit_of(path)
    return func in names or (u is not None and f"{u}_{func}" in names) or (u is None and f"main_{func}" in names)


def git_show(rev, path):
    r = subprocess.run(["git", "show", f"{rev}:{path}"], capture_output=True, text=True)
    return r.stdout if r.returncode == 0 else None


def c_files(paths):
    for p in paths:
        if os.path.isfile(p):
            yield p
            continue
        for dp, _, names in sorted(os.walk(p)):
            for n in sorted(names):
                if n.endswith(".c"):
                    yield os.path.join(dp, n)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--list", action="store_true")
    ap.add_argument("--check", action="store_true")
    ap.add_argument("--range", metavar="BASE")
    ap.add_argument("--head", default="HEAD")
    ap.add_argument("paths", nargs="*")
    args = ap.parse_args(argv)
    if args.range and not args.check:
        print("usage: fakematch.py --check --range BASE [--head HEAD]", file=sys.stderr)
        return 2
    paths = args.paths or [d for d in SOURCE_DIRS if os.path.isdir(d)]
    if not args.check:
        n = 0
        for p in c_files(paths):
            for line, name, classes, _ in markers(open(p, encoding="utf-8", errors="replace").read()):
                print(f"{p}:{line}: {name or '?'}: {', '.join(classes)}")
                n += 1
        print(f"fakematch: {n} marker(s)", file=sys.stderr)
        return 0
    total = 0
    for p in c_files(paths):
        for line, msg in marker_problems(open(p, encoding="utf-8", errors="replace").read()):
            print(f"{p}:{line}: {msg}")
            total += 1
    reg = "src/pc/functest/main.c"
    if args.range:
        # Every FAKEMATCH function of the HEAD tree (not only the files the range changed) must have a registry row at HEAD: a
        # later commit that drops only the row, and a promotion of a function that never had one, are both findings.
        base, head = args.range, args.head
        old, new = registry_names(git_show(base, reg) or ""), registry_names(git_show(head, reg) or "")
        names = subprocess.run(["git", "grep", "-l", "FAKEMATCH(", head, "--", *SOURCE_DIRS],
                               capture_output=True, text=True).stdout.split()
        files = sorted(n.split(":", 1)[1] for n in names if n.endswith(".c"))
        read = lambda p: git_show(head, p) or ""
    else:
        # The no-range run (make hygiene): the working tree's markers against the working tree's registry.
        old = None
        new = registry_names(open(reg, encoding="utf-8").read()) if os.path.isfile(reg) else set()
        files = list(c_files(paths))
        read = lambda p: open(p, encoding="utf-8", errors="replace").read()
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import devicelint   # imported here: devicelint imports this module for the marker classes
    tmp = None
    if args.range:
        # The layouts of the reviewed revision, not of the working tree: a later header edit must not change an old commit's verdict.
        tmp = tempfile.TemporaryDirectory(prefix="fakematch-")
        tar = subprocess.run(["git", "archive", head, "include"], capture_output=True)
        if tar.returncode == 0:
            subprocess.run(["tar", "-x", "-C", tmp.name], input=tar.stdout, check=True)
        inc = os.path.join(tmp.name, "include")
        inc = inc if os.path.isdir(inc) else None
    else:
        inc = "include" if os.path.isdir("include") else None
    for p in files:
        p = os.path.normpath(p)
        text = read(p)
        funcs = marked(text)
        if funcs:
            # A marker never stands over a UB-class form (EXCLUDED), whatever classes it names: devicelint's own D14/D16 walk finds them.
            for func, sites in sorted(devicelint.source_ub_sites(text, set(funcs), inc).items()):
                for line, cls, site, msg in sites:
                    print(f"{p}:{line}: {func}: FAKEMATCH function holds an excluded UB-class form ({cls}: {EXCLUDED[cls]}): "
                          f"`{site}`: {msg}; it stays FUNCTIONAL")
                    total += 1
        for func in funcs:
            if has_row(new, p, func):
                continue
            if old is not None and has_row(old, p, func):
                print(f"{p}: {func}: FAKEMATCH function lost its functest registry row (it must keep its functest)")
            else:
                print(f"{p}: {func}: FAKEMATCH function has no functest registry row (it must keep its functest)")
            total += 1
    if tmp is not None:
        tmp.cleanup()
    print(f"fakematch --check: {total} finding(s)", file=sys.stderr)
    return 1 if total else 0


if __name__ == "__main__":
    sys.exit(main())
