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
import re, subprocess, sys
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


def decls(text):
    """{(name, form)} with form = ('v', type, dims) or ('f', ret, params)."""
    out = set()
    for m in VAR.finditer(text):
        dims = tuple(d.strip("[] \t\n") for d in re.findall(r"\[[^\]]*\]", m.group(3)))
        out.add((m.group(2), ("v", ntype(m.group(1)), dims)))
    for m in FUN.finditer(text):
        if KW & set(re.findall(r"\w+", m.group(1))):            # `return Card_probe(x);` at column 0: type `return`, not a declaration
            continue
        if "static" in m.group(1).split():                      # a static function is its file's own, never the global of another file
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


def conflicts(old, new, theirs_files):
    """[(line)] for the declarations of `new` (text) that are not in `old` (text) and disagree with another file's: `theirs_files` is [(name, text)]."""
    fresh = decls(new) - decls(old)
    theirs = {}
    for fn, text in theirs_files:
        for name, form in decls(text):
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


def main_range(a, b):
    try:
        for c in (a, b):
            git("rev-parse", "--verify", "--quiet", c + "^{commit}")
        names = {}                                        # path in B -> its path in A (a renamed file's old text is its source's)
        for row in git("diff", "--name-status", "-M", "--diff-filter=AMR", a, b, "--", "src").splitlines():
            f = row.split("\t")
            if f[-1].endswith(".c"):
                names[f[-1]] = f[1] if f[0].startswith("R") else f[-1]
        bad = 0
        for p, src in names.items():
            d = p.rsplit("/", 1)[0]
            try:
                old = git("show", f"{a}:{src}")
            except RuntimeError:
                old = ""                                  # a new file: every declaration counts
            sibs = [s for s in git("ls-tree", "--name-only", b, d + "/").split() if s.endswith(".c") and s != p]
            others = [(s.rsplit("/", 1)[1], git("show", f"{b}:{s}")) for s in sibs]
            for line in conflicts(old, git("show", f"{b}:{p}"), others):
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
