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
tree's include/, with --range from the --head revision's include/). It checks the body (m7-retrolint1): the marked definition must equal the
FUNCTIONAL one the promotion replaced, the newest version in the first-parent git history where the function is not marked (normally
the `#ifdef NON_MATCHING` one), token for token with comments removed. Only the wrapper, the marker and comments may change; a
consistent one-to-one rename of default names (`func_`/`D_`/`var_`/`temp_`/`spNN`/`argN`/`unkNN`/`fNN`, never a keyword or a base
type) by a later naming pass is no finding; a rename of the function itself and a move to another file are followed. A changed
declaration or statement, and a promotion straight from INCLUDE_ASM, are findings; a body listed with its token hash in
config/fakematch_body_acknowledged.txt is accepted as it is (any later edit is checked again). It also checks the functest rule: every marked function needs a row in `src/pc/functest/main.c`'s registry (`name`, `<unit>_name` or `main_name`);
without a range, the working tree's markers against the working tree's registry. With `--range BASE [--head HEAD]` (HEAD by
default), every marked function of the HEAD tree against HEAD's registry (a row lost since BASE is named as lost). Stdlib only. Exit 0
clean, 1 findings, 2 usage error.
"""
import argparse
import functools
import hashlib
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


@functools.lru_cache(maxsize=4096)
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


# --- The body check (m7-retrolint1, retro 2026-11-17 proposal 1): a FAKEMATCH body is the FUNCTIONAL body it replaced.
# The promotion may remove the `#ifdef NON_MATCHING` / `INCLUDE_ASM` wrapper, add the marker and change comments; nothing else.
# Cases: m7-fakematch1 r1 review #2 (st13 func_80109BEC, `u8 sel` -> `s32 sel`), m7-fakematch6 r1 review #1 (st0c func_801028DC
# family, `s32 entry, rec;` -> `s32 rec;`).
TOKEN_RE = re.compile(r"""
    (?P<pp>^[ \t]*\#(?:[^\n\\]|\\.)*)                   # a preprocessor line (with continuations): one token
  | (?P<str>"(?:[^"\\\n]|\\.)*"|'(?:[^'\\\n]|\\.)*')
  | (?P<id>[A-Za-z_]\w*)
  | (?P<num>\.?\d(?:[\w.]|[eEpP][+-])*)
  | (?P<op>->|\+\+|--|<<=|>>=|<<|>>|<=|>=|==|!=|&&|\|\||[-+*/%&|^]=|\.\.\.|[^\s])
""", re.M | re.S | re.X)
COMMENT_RE = re.compile(r"/\*.*?\*/|//[^\n]*", re.S)
# Identifiers a rename never touches: C keywords and the base types (a `u8` -> `s32` change is a declaration change, not a name).
FIXED_IDS = set("""auto break case char const continue default do double else enum extern float for goto if inline int long register
    return short signed sizeof static struct switch typedef union unsigned void volatile while
    s8 s16 s32 s64 u8 u16 u32 u64 sint8 sint16 sint32 uint8 uint16 uint32 NULL""".split())
# Decompiler and default names, which the naming pass (a `[sym]` commit) may replace: a consistent rename of these is no finding.
HEX = r"(?=[0-9A-F]*\d)[0-9A-F]+"
DEFAULT_NAME_RE = re.compile(rf"^(?:func_[0-9A-Fa-f]{{8}}|D_[0-9A-Fa-f]{{8}}\w*|jtbl_\w+|(?:var|temp|phi|saved_reg)_\w+|sp{HEX}(?:_\w+)?"
                             rf"|arg\d+|(?:unk|f|pad|field_){HEX})$")


def tokens(text):
    """[(kind, text, line)] of C text with its comments removed (each comment's newlines kept, so lines stay right)."""
    clean = COMMENT_RE.sub(lambda m: " " + "\n" * m.group(0).count("\n"), text)
    out = []
    for m in TOKEN_RE.finditer(clean):
        kind = m.lastgroup
        tok = m.group(0)
        if kind == "pp":
            tok = " ".join(tok.replace("\\\n", " ").split())
        out.append((kind, tok, clean.count("\n", 0, m.start()) + 1))
    return out


@functools.lru_cache(maxsize=512)
def definitions(text):
    """{name: [(header+body tokens, line, under_non_matching)]} of the function definitions of a C file's text. A definition is
    `name ( ... ) {` at brace depth 0; its header runs back to the previous `;`, `}` or preprocessor line. under_non_matching:
    one enclosing condition names NON_MATCHING (the FUNCTIONAL wrapper)."""
    toks = tokens(text)
    out = {}
    depth = 0
    stack = []          # enclosing #if texts
    i = 0
    n = len(toks)
    while i < n:
        kind, tok, line = toks[i]
        if kind == "pp":
            d = tok[1:].strip().split(None, 1)
            word = d[0] if d else ""
            if word in ("if", "ifdef", "ifndef"):
                stack.append(tok)
            elif word == "endif" and stack:
                stack.pop()
            i += 1
            continue
        if tok == "{":
            depth += 1
        elif tok == "}":
            depth = max(0, depth - 1)
        elif depth == 0 and kind == "id" and i + 1 < n and toks[i + 1][1] == "(" and tok not in FIXED_IDS:
            j, par = i + 1, 0
            while j < n:
                if toks[j][1] == "(":
                    par += 1
                elif toks[j][1] == ")":
                    par -= 1
                    if par == 0:
                        break
                j += 1
            if j + 1 < n and toks[j + 1][1] == "{":
                k, b = j + 1, 0
                while k < n:
                    if toks[k][0] != "pp" and toks[k][1] == "{":
                        b += 1
                    elif toks[k][0] != "pp" and toks[k][1] == "}":
                        b -= 1
                        if b == 0:
                            break
                    k += 1
                h = i
                while h > 0 and toks[h - 1][0] != "pp" and toks[h - 1][1] not in (";", "}"):
                    h -= 1
                body = [(kd, t) for kd, t, _ in toks[h:k + 1]]
                out.setdefault(tok, []).append((body, toks[h][2], any("NON_MATCHING" in s for s in stack)))
                i = k + 1
                continue
        i += 1
    return out


def pick_definition(defs, name):
    """The definition of `name` to compare: the one under a NON_MATCHING condition when there are several."""
    cands = defs.get(name) or []
    for c in cands:
        if c[2]:
            return c
    return cands[0] if cands else None


def rename_map(old, new):
    """{old id: new id} when the two token lists differ only by a consistent one-to-one rename of default names (the naming pass),
    else None. Equal lists give {}."""
    if len(old) != len(new):
        return None
    fwd, back = {}, {}
    for (ko, to), (kn, tn) in zip(old, new):
        if to == tn:
            if fwd.get(to, to) != to or back.get(tn, tn) != tn:
                return None
            fwd[to] = back[tn] = to
            continue
        if ko != "id" or kn != "id" or to in FIXED_IDS or tn in FIXED_IDS or not DEFAULT_NAME_RE.match(to):
            return None
        if fwd.setdefault(to, tn) != tn or back.setdefault(tn, to) != to:
            return None
    return {a: b for a, b in fwd.items() if a != b}


def first_difference(old, new):
    """(index, old snippet, new snippet) of the first token where two token lists part."""
    i = 0
    while i < min(len(old), len(new)) and old[i] == new[i]:
        i += 1
    snip = lambda t: " ".join(x for _, x in t[max(0, i - 3):i + 4]) or "(end)"
    return i, snip(old), snip(new)


def git_lines(*args):
    r = subprocess.run(["git", *args], capture_output=True, text=True)
    return r.stdout.splitlines() if r.returncode == 0 else []


def holds_asm(text, name):
    """The file's text keeps `name` as assembly (an INCLUDE_ASM line naming it)."""
    return re.search(rf"^[ \t]*INCLUDE_ASM\([^\n]*\b{re.escape(name)}\b", text, re.M) is not None


def functional_version(func, path, rev, body, hops=6):
    """The version a FAKEMATCH promotion replaced: walk the first-parent history of `path` back from `rev` (inclusive) to the
    newest version in which `func` is not marked. `body` is the marked definition's tokens (the newest version's). Returns
    (commit, path, name, definition) with definition None when that version keeps the function as INCLUDE_ASM, or None when the
    history holds no such version. A rename on the way (the naming pass) is followed by the definition that maps onto the newer
    one; a function that moved files (a unit split) is followed to the file that held it at the parent of the commit it appears in."""
    name = func
    for _ in range(hops):
        oldest = None
        for c in git_lines("log", "--first-parent", "--format=%H", rev, "--", path):
            text = git_show(c, path)
            if text is None:
                break
            defs = definitions(text)
            cur = pick_definition(defs, name)
            if cur is None:
                for other, lst in defs.items():
                    for d in lst:
                        m = rename_map(d[0], body)
                        if m is not None and m.get(other, other) == name and other != name:
                            name, cur = other, d
                            break
                    if cur is not None:
                        break
            if cur is None:
                if holds_asm(text, name):
                    return (c, path, name, None)
                oldest = c          # not in this file yet at c: it came from another file
                break
            if name not in marked(text):
                return (c, path, name, cur)
            body = cur[0]
            oldest = c
        if oldest is None:
            return None
        parent = git_lines("rev-parse", "--verify", "-q", f"{oldest}^")
        if not parent:
            return None
        # where it came from: git's rename/copy source of the file (a split, possibly renaming the function too), else a file of
        # the parent that holds the name
        cands = [ln.split("\t")[1] for ln in git_lines("diff", "--name-status", "-M", "-C", parent[0], oldest, "--", *SOURCE_DIRS)
                 if ln[:1] in "RC" and ln.split("\t")[-1] == path]
        cands += [h.split(":", 1)[1] for h in git_lines("grep", "-l", "-w", "-e", name, parent[0], "--", *SOURCE_DIRS)]
        found = None
        for p in cands:
            if not p.endswith(".c"):
                continue
            text = git_show(parent[0], p) or ""
            defs = definitions(text)
            if name in defs or holds_asm(text, name) or any(
                    (rename_map(d[0], body) or {}).get(o) == name for o, lst in defs.items() for d in lst):
                found = p
                break
        if found is None or (found == path and rev == parent[0]):
            return None
        rev, path = parent[0], found
    return None


ACK_PATH = "config/fakematch_body_acknowledged.txt"


def body_hash(toks):
    """A short hash of a definition's tokens (comments are not tokens): an acknowledged body is this exact body."""
    return hashlib.sha1("\x00".join(t for _, t in toks).encode()).hexdigest()[:16]


def parse_ack(text):
    """{(path, function): hash} of the acknowledged bodies (ACK_PATH: `path function hash reason...`, `#` comments)."""
    out = {}
    for line in (text or "").splitlines():
        f = line.split("#", 1)[0].split()
        if len(f) >= 3:
            out[(os.path.normpath(f[0]), f[1])] = f[2]
    return out


def body_findings(path, func, text, rev, ack=None):
    """[message] for a marked function whose definition is not the FUNCTIONAL one it replaced (comments aside, and a consistent
    rename of default names by a later naming pass aside). `text` is the newest version of `path`; history from `rev`."""
    cur = pick_definition(definitions(text), func)
    if cur is None:
        return []
    if ack and ack.get((os.path.normpath(path), func)) == body_hash(cur[0]):
        return []       # acknowledged: this exact body was accepted although it is not the FUNCTIONAL one (ACK_PATH says why)
    old = functional_version(func, path, rev, cur[0])
    if old is None:
        return []       # no earlier version to compare with (a history that starts marked): nothing to check
    commit, opath, oname, odef = old
    where = f"{opath} at {commit[:12]}" + (f", then named {oname}" if oname != func else "")
    if odef is None:
        return [f"{func}: FAKEMATCH promoted from INCLUDE_ASM ({where}): a FAKEMATCH is a FUNCTIONAL body that already builds "
                "byte-identical, unchanged"]
    if rename_map(odef[0], cur[0]) is not None:
        return []
    i, was, now = first_difference(odef[0], cur[0])
    return [f"{func}: FAKEMATCH body differs from the FUNCTIONAL body it replaced ({where}): `{was}` -> `{now}`; only the "
            "wrapper, the marker and comments may change"]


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
    if args.range:
        ack = parse_ack(git_show(args.head, ACK_PATH))
    else:
        ack = parse_ack(open(ACK_PATH, encoding="utf-8").read() if os.path.isfile(ACK_PATH) else "")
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
        for func in sorted(funcs):
            # The promoted body is the FUNCTIONAL body it replaced (git history; the working tree's history starts at HEAD).
            for msg in body_findings(p, func, text, head if args.range else "HEAD", ack):
                print(f"{p}: {msg}")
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
