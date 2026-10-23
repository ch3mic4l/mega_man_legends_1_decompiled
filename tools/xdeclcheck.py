#!/usr/bin/env python3
"""xdeclcheck.py --range A B    : the cross-file declaration rule over every .c file under src/ that changed between the commits A and B: its changed or
                                 added file-scope declarations against the other *.c files of the same directory, in B. Reads everything from git (any checkout
                                 that has both commits). Exit 0 clean, 1 conflicts, 2 usage or setup error.
   xdeclcheck.py ORIG NEW OTHERDIR : the same for one file (the swarm's call): cross-file declaration rule for an overlay split into several translation units.

Every file-scope declaration or definition in NEW that is not in ORIG (a changed or added line) is compared with the declarations and
definitions of the same name in the *.c files of OTHERDIR (the other files of the same overlay). One global must be declared the same way
everywhere: same type, array or not (an unsized `[]` matches any bound), and a function with the same prototype (`()` matches any).
Prints one line per conflict and exits 1. Text level (column-0 lines): `extern T D_x[...];`, `T func_x(args);`, `T func_x(args) {`.
Run it as `.venv/bin/python tools/xdeclcheck.py ...` (stdlib only)."""
import functools, re, subprocess, sys
from pathlib import Path

QUAL = {"extern", "static", "register"}
KW = {"return", "else", "if", "while", "for", "switch", "case", "do", "sizeof", "goto", "break", "continue"}     # a statement, never a declaration (declcheck.py)
VAR = re.compile(r"^extern\s+([^;(){}=]*?)\b([A-Za-z_]\w*)\s*((?:\[[^\]]*\]\s*)*);", re.M)
FUN = re.compile(r"^(?:extern\s+)?([A-Za-z_][^;(){}=:]*?)\b(?!(?:if|for|while|switch|return|sizeof|else|do)\b)([A-Za-z_]\w*)\s*\(([^;{}]*)\)\s*(;|\{|$)", re.M)


def ntype(t):
    t = re.sub(r"\s*\*\s*", " * ", t).split()
    return " ".join(w for w in t if w not in QUAL)


def nparams(p):
    p = p.strip()
    if p == "":
        return None                                  # unprototyped: matches anything
    out = []
    for a in re.split(r",", re.sub(r"\([^()]*\)", "()", p)):
        a = a.strip()
        if a in ("void", "..."):
            out.append(a); continue
        a = re.sub(r"\[[^\]]*\]\s*$", " *", a)
        toks = re.sub(r"\s*\*\s*", " * ", a).split()
        if len(toks) > 1 and re.match(r"^[A-Za-z_]\w*$", toks[-1]) and toks[-1] not in ("int", "char", "short", "long", "unsigned", "float", "double", "void"):
            toks = toks[:-1]
        out.append(ntype(" ".join(toks)))
    return tuple(out)


@functools.lru_cache(maxsize=None)
def decls(text):
    """{(name, form)} with form = ('v', type, dims) or ('f', ret, params)."""
    out = set()
    for m in VAR.finditer(text):
        if "static" in m.group(1).split():
            continue                                             # internal linkage: not one global across files
        dims = tuple(d.strip("[] \t\n") for d in re.findall(r"\[[^\]]*\]", m.group(3)))
        out.add((m.group(2), ("v", ntype(m.group(1)), dims)))
    for m in FUN.finditer(text):
        if "static" in m.group(1).split():
            continue                                             # a file-local helper: its name may differ in type from another file's
        if KW & set(re.findall(r"\w+", m.group(1))):            # `return Card_probe(x);` at column 0: type `return`, not a declaration
            continue
        out.add((m.group(2), ("f", ntype(m.group(1)), nparams(m.group(3)))))
    return out


def compatible(a, b):
    if a[0] != b[0] or a[1] != b[1]:
        return False
    if a[0] == "v":
        return len(a[2]) == len(b[2]) and all(x == y or not x or not y for x, y in zip(a[2], b[2]))
    return a[2] is None or b[2] is None or a[2] == b[2]


def show(name, form):
    if form[0] == "v":
        return f"{form[1]} {name}{''.join('[' + d + ']' for d in form[2])}"
    return f"{form[1]} {name}({'void' if form[2] == () else ', '.join(form[2]) if form[2] is not None else ''})"


def conflicts(old, new, theirs_files, funcs_only=False, names=None):
    """[(line)] for the declarations of `new` (text) that are not in `old` (text) and disagree with another file's: `theirs_files` is [(name, text)].
    `funcs_only`: only the functions of `new` are judged, against the functions of the others (main's and the headers' globals are viewed as
    different types in different places on purpose, an address read as an array here and a scalar there; a function has one signature);
    `names`, if given, limits the judged names."""
    fresh = decls(new) - decls(old)
    if funcs_only:
        fresh = {d for d in fresh if d[1][0] == "f" and (names is None or d[0] in names)}
    theirs = {}
    for fn, text in theirs_files:
        for name, form in decls(text):
            if not funcs_only or form[0] == "f":
                theirs.setdefault(name, []).append((form, fn))
    out = []
    for name, form in sorted(fresh, key=lambda x: x[0]):
        for oform, fn in theirs.get(name, []):
            if not compatible(form, oform):
                out.append(f"XDECL {name}: `{show(name, form)}` here, `{show(name, oform)}` in {fn}: one declaration per global across the overlay's files")
    return out


def git(*args):
    r = subprocess.run(["git", *args], capture_output=True, text=True)
    if r.returncode:
        raise RuntimeError(f"git {' '.join(args)}: {r.stderr.strip() or 'exit ' + str(r.returncode)}")
    return r.stdout


_GLOBAL = {}


def global_sources(b, p):
    """([(name, text)], {function names}) a changed file `p` is also compared with, in B (functions only, see `conflicts`): the definitions of
    `src/main/*.c` and the declarations of `include/**/*.h` except `include/ovl/` (an overlay's own declarations: overlays share addresses). Only
    the functions that main defines count: an overlay function at the address of another overlay's is a different function. Overlays redeclare
    main's functions as a matter of course, so only a signature that disagrees is a conflict. Files outside `src/ovl/` are not compared."""
    if not p.startswith("src/ovl/"):
        return [], set()
    if b not in _GLOBAL:
        mains = [(s, git("show", f"{b}:{s}")) for s in git("ls-tree", "--name-only", b, "src/main/").split() if s.endswith(".c")]
        heads = [(s, git("show", f"{b}:{s}")) for s in git("ls-tree", "-r", "--name-only", b, "include/").split()
                 if s.endswith(".h") and not s.startswith("include/ovl/")]
        names = {n for _, t in mains for n, form in decls(t) if form[0] == "f"}
        _GLOBAL[b] = (mains + heads, names)
    return _GLOBAL[b]


def main_range(a, b):
    try:
        for c in (a, b):
            git("rev-parse", "--verify", "--quiet", c + "^{commit}")
        names = [p for p in git("diff", "--no-renames", "--name-only", "--diff-filter=AM", a, b, "--", "src").split() if p.endswith(".c")]
        bad = 0
        for p in names:
            d = p.rsplit("/", 1)[0]
            try:
                old = git("show", f"{a}:{p}")
            except RuntimeError:
                old = ""                                  # a new file: every declaration counts
            sibs = [s for s in git("ls-tree", "--name-only", b, d + "/").split() if s.endswith(".c") and s != p]
            others = [(s.rsplit("/", 1)[1], git("show", f"{b}:{s}")) for s in sibs]
            new = git("show", f"{b}:{p}")
            gfiles, gnames = global_sources(b, p)
            for line in conflicts(old, new, others) + conflicts(old, new, gfiles, funcs_only=True, names=gnames):
                bad = 1
                print(f"{p}: {line}")
    except RuntimeError as e:
        print(f"xdeclcheck --range: {e}", file=sys.stderr)
        return 2
    return bad


def main():
    args = sys.argv[1:]
    if args[:1] == ["--range"]:
        if len(args) != 3:
            print("usage: xdeclcheck.py --range A B", file=sys.stderr)
            return 2
        return main_range(args[1], args[2])
    if len(args) != 3 or args[0].startswith("--"):
        print("usage: xdeclcheck.py --range A B | xdeclcheck.py ORIG NEW OTHERDIR", file=sys.stderr)
        return 2
    orig, new, other = Path(args[0]).read_text(errors="replace"), Path(args[1]).read_text(errors="replace"), Path(args[2])
    lines = conflicts(orig, new, [(p.name, p.read_text(errors="replace")) for p in sorted(other.glob("*.c"))])
    for l in lines:
        print(l)
    return 1 if lines else 0


if __name__ == "__main__":
    sys.exit(main())
