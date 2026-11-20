#!/usr/bin/env python3
"""The FAKEMATCH tier: byte-identical C that keeps one marked style device (user ruling 2026-11-16).

    .venv/bin/python tools/fakematch.py [--list] [PATH...]
    .venv/bin/python tools/fakematch.py --check [--range BASE [--head HEAD]] [PATH...]

Tiers: ASM -> FUNCTIONAL -> FAKEMATCH -> MATCHING. A FUNCTIONAL body that already builds byte-identical through a refused
device that is only a matter of style may become plain C on the PS1 side, with a marker directly above the definition:

    /* FAKEMATCH(<class>[, <class>...]): <one line: what the device is, and the ruling date that refused it> */

The unchanged-body path removes the `#ifdef NON_MATCHING` / `INCLUDE_ASM` wrapper. Under the 2026-11-18 ruling an edited
FUNCTIONAL body may also be promoted with `/* FAKEMATCH(<class>, edited body): ... */` if its only devices are the named
allowed classes. Record a byte-identical linked comparison in the report and keep the registered functest in either case.
The ruling also admits F1 one-statement `do { S; } while (0);` and F2 D12 identical arms as marked devices.
`tools/progress.py` counts it as FAKEMATCH (apart from MATCHING); `tools/devicelint.py` accepts the
findings of the named classes in it and still flags everything else; an excluded (UB) class is never accepted.

`--list` prints one line per marker (file:line, function, classes). `--check` checks every marker of the files (default
src/main, src/ovl, src/logo): a known class, no excluded class, a definition right below it, and a one-line text. It also checks
that the marked function's body holds no excluded UB-class form (a cast word read or store over narrower fields: D14's +0x15C casts, D16's
cast stores and the `cast-read` reads, found by tools/devicelint.py's own walk, `source_ub_sites`; the record layouts come from the working
tree's include/, with --range from the --head revision's include/). It checks the body in range mode only (m7-retrolint1,
fixed by m7-retrolint1fix): without the edited-body modifier, the marked definition must be the FUNCTIONAL one the
promotion replaced (normally the `#ifdef NON_MATCHING` one), token for token
with comments removed (a lexer that keeps string/character literals and directive literals as written). The history of the file is
walked back commit by commit (git's simplified history, so a lane's own commits) to the promotion; in each parent the function is
found by name, else by its place among the file's definitions (a rename in the same commit as a body change is still seen), and a
move to another file is followed. The edited-body modifier must be present at promotion and retained. Later revisions are
checked against the promoted body in either path. A later `[sym]` commit's consistent one-to-one rename of default names (`func_`/`D_`/`var_`/`temp_`/`spNN`/
`argN`/`unkNN`/`fNN`) into names that are neither default names nor symbols the file already has is applied before the comparison.
A changed declaration or statement, a promotion straight from INCLUDE_ASM and a lineage
that cannot be traced through a parent are findings. A post-promotion swap of PC-side macros is allowed when the PS1
preprocessor emits identical function tokens before and after the swap (user 2026-11-19). Shared-header renames may also account
for post-promotion edits, including a one-element array access replaced by a scalar at the same offset and width.
It also checks the functest rule:
every marked function needs a row in `src/pc/functest/main.c`'s registry (`name`, `<unit>_name` or `main_name`);
without a range, the working tree's markers against the working tree's registry. With `--range BASE [--head HEAD]` (HEAD by
default), every marked function of the HEAD tree against HEAD's registry (a row lost since BASE is named as lost). Exit 0
clean, 1 findings, 2 usage error.
"""
import argparse
import difflib
import functools
import os
import re
import subprocess
import sys
import tempfile
from contextlib import contextmanager
from pathlib import Path

# class: (what it is, the devicelint rule ids a marker of this class accepts)
ALLOWED = {
    "D7": ("a one-use pointer, or a pointer held across calls (D7, refused 2026-10-26 / 11-02; R2 scope 11-11)", {"D7"}),
    "countdown-row": ("the countdown row pointer formed before rand() and read after it (refused 2026-11-07)", {"D7"}),
    "frame-pad": ("a frame-sibling pad local (refused 2026-11-01 / 11-07 outside one same-file sibling)", {"D5", "D6"}),
    "reload-block": ("a `do { } while (0)` reload boundary (refused 2026-11-03)", {"D1"}),
    "F1": ("a one-statement `do { S; } while (0)` boundary (ruling 2026-11-18)", {"F1"}),
    "D12": ("duplicate identical if/else arms (F2, ruling 2026-11-18)", {"D12"}),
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
EDITED_BODY = "edited body"


def parse_classes(text):
    return [c.strip() for c in text.split(",") if c.strip()]


def _markers(text):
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


def markers(text):
    """[(line, function or None, [device classes], note)] for markers directly above definitions."""
    return [(line, name, [c for c in args if c != EDITED_BODY], note) for line, name, args, note in _markers(text)]


def edited_marker(text, func):
    """Whether the function's marker declares an edited body and names only allowed devices."""
    return any(name == func and len(args) > 1 and args.count(EDITED_BODY) == 1
               and all(c == EDITED_BODY or c in ALLOWED for c in args)
               for _, name, args, _ in _markers(text))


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
    for line, name, args, note in _markers(text):
        classes = [c for c in args if c != EDITED_BODY]
        spans.add(line)
        if args.count(EDITED_BODY) > 1:
            out.append((line, "FAKEMATCH marker repeats the edited body modifier"))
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


# --- The body check (m7-retrolint1): compare with the FUNCTIONAL body and allow edits declared at promotion (2026-11-18).
# Cases: m7-fakematch1 r1 review #2 (st13 func_80109BEC, `u8 sel` -> `s32 sel`), m7-fakematch6 r1 review #1 (st0c func_801028DC
# family, `s32 entry, rec;` -> `s32 rec;`).
# One lexer for comments, literals and directives together (m7-retrolint1fix, review #4): a comment delimiter inside a string or
# character literal is literal text, and a directive keeps its literals as written (only the whitespace outside them is folded).
LEX_RE = re.compile(r"""
    (?P<ws>\s+)
  | (?P<com>/\*.*?(?:\*/|\Z)|//[^\n]*)
  | (?P<str>"(?:[^"\\\n]|\\.)*"|'(?:[^'\\\n]|\\.)*')
  | (?P<id>[A-Za-z_]\w*)
  | (?P<num>\.?\d(?:[\w.]|[eEpP][+-])*)
  | (?P<cont>\\\n)
  | (?P<op>->|\+\+|--|<<=|>>=|<<|>>|<=|>=|==|!=|&&|\|\||[-+*/%&|^]=|\.\.\.|.)
""", re.S | re.X)
# Identifiers a rename never touches: C keywords and the base types (a `u8` -> `s32` change is a declaration change, not a name).
FIXED_IDS = set("""auto break case char const continue default do double else enum extern float for goto if inline int long register
    return short signed sizeof static struct switch typedef union unsigned void volatile while
    s8 s16 s32 s64 u8 u16 u32 u64 sint8 sint16 sint32 uint8 uint16 uint32 NULL""".split())
# Decompiler and default names, which the naming pass (a `[sym]` commit) may replace: a consistent rename of these is no finding.
HEX = r"(?=[0-9A-F]*\d)[0-9A-F]+"
DEFAULT_NAME_RE = re.compile(rf"^(?:func_[0-9A-Fa-f]{{8}}|D_[0-9A-Fa-f]{{8}}\w*|jtbl_\w+|(?:var|temp|phi|saved_reg)_\w+|sp{HEX}(?:_\w+)?"
                             rf"|arg\d+|(?:unk|f|pad|field_){HEX})$")


def tokens(text):
    """[(kind, text, line)] of C text with its comments removed. A preprocessor line (`#` first on its line, with its
    continuations and the comments inside it) is one `pp` token: its literals as written, every run of whitespace and comments
    between its parts one space, a backslash-newline splice removed (it adds no space). Lines are the source lines."""
    out = []
    pos, line, bol = 0, 1, True
    pp = None           # (parts, line) of the directive being read
    while pos < len(text):
        m = LEX_RE.match(text, pos)
        kind, tok = m.lastgroup, m.group(0)
        pos = m.end()
        nl = tok.count("\n")
        if pp is not None:
            if kind == "ws" and nl:
                out.append(("pp", _pp_text(pp[0]), pp[1]))
                pp = None
            elif kind == "cont":
                pass            # a splice joins its lines and means nothing else (review #3: `M\` + `(x)` is `M(x)`)
            elif kind in ("ws", "com"):
                pp[0].append(" ")
            else:
                pp[0].append(tok)
        elif kind == "op" and tok == "#" and bol:
            pp = (["#"], line)
        elif kind not in ("ws", "com", "cont"):
            out.append((kind, tok, line))
        line += nl
        if kind == "ws":
            bol = bol or bool(nl)
        elif kind != "com":
            bol = False
    if pp is not None:
        out.append(("pp", _pp_text(pp[0]), pp[1]))
    return out


def _pp_text(parts):
    """A directive's text: the parts as written, each run of separators one space, `# define` read as `#define`."""
    out = []
    for p in parts:
        if p != " " or (out and out[-1] != " "):
            out.append(p)
    text = "".join(out).strip()
    return "#" + text[1:].lstrip()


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


def asm_names(text):
    """[(line, name)] of the INCLUDE_ASM lines of a file's text."""
    return [(text.count("\n", 0, m.start()) + 1, m.group(1))
            for m in re.finditer(r"^[ \t]*INCLUDE_ASM\([^\n]*?,\s*(\w+)\s*\)", text, re.M)]


def entries(text):
    """The function names of a file's text in source order (definitions and INCLUDE_ASM lines, each name once)."""
    seen, out = set(), []
    items = [(d[1], name) for name, lst in definitions(text).items() for d in lst] + asm_names(text)
    for _, name in sorted(items):
        if name not in seen:
            seen.add(name)
            out.append(name)
    return out


def predecessor(name, new_text, old_text):
    """(old name, old definition tokens or None when it is INCLUDE_ASM only, marked) of the function `name` of new_text in an
    older version of the file, or None. Found by name, else by its place (m7-retrolint1fix, review #3): the definitions of the two
    versions aligned in source order, a name of the new version that stands where a name of the old one stood (and that old name
    gone) is that function renamed. This is independent of the bodies, so a rename and a body change in one commit are seen."""
    if old_text is None:
        return None
    defs = definitions(old_text)
    old = name if (name in defs or holds_asm(old_text, name)) else None
    if old is None:
        new_seq, old_seq = entries(new_text), entries(old_text)
        sm = difflib.SequenceMatcher(None, old_seq, new_seq, autojunk=False)
        for op, i1, i2, j1, j2 in sm.get_opcodes():
            if op == "replace" and i2 - i1 == j2 - j1 and name in new_seq[j1:j2]:
                cand = old_seq[i1 + new_seq[j1:j2].index(name)]
                if cand not in new_seq:
                    old = cand
        if old is None:
            return None
    d = pick_definition(defs, old)
    return (old, d[0] if d else None, old in marked(old_text))


@functools.lru_cache(maxsize=256)
def file_graph(rev, path):
    """{commit: ([parent, ...], subject)} of the commits that changed `path` up to `rev`, newest first (git's simplified history:
    a merge that took the file from one side is followed down that side; parents are rewritten to the earlier changes)."""
    out = {}
    for ln in git_lines("log", "--parents", "--format=%H%x00%P%x00%s", rev, "--", path):
        if ln.count("\x00") == 2:
            h, ps, subj = ln.split("\x00")
            out[h] = (ps.split(), subj)
    return out


@functools.lru_cache(maxsize=1024)
def file_scope_names(text):
    """The names a C file's text declares at file scope: identifiers at brace and paren depth 0 (definitions, externs, typedefs,
    globals), the INCLUDE_ASM names and the `#define`d names."""
    out, brace, par = set(), 0, 0
    for kind, tok, _ in tokens(text or ""):
        if kind == "pp":
            m = re.match(r"#define\s+(\w+)", tok)
            if m:
                out.add(m.group(1))
        elif tok in "{}":
            brace = max(0, brace + (1 if tok == "{" else -1))
        elif tok in "()":
            par = max(0, par + (1 if tok == "(" else -1))
        elif kind == "id" and brace == 0 and par == 0 and tok not in FIXED_IDS:
            out.add(tok)
    return out | {n for _, n in asm_names(text or "")}


def declared_at(rev, path, text, name):
    """`name` is a file-scope symbol at `rev`: in `path` (whose text is `text`) or in any other source file or header there."""
    if name in file_scope_names(text):
        return True
    for h in git_lines("grep", "-l", "-w", "-e", name, rev, "--", *SOURCE_DIRS, "include"):
        q = h.split(":", 1)[1]
        if q != path and name in file_scope_names(git_show(rev, q)):
            return True
    return False


def sym_renames(subject, old_def, new_def, old_text, new_text, old_path, new_path, parent, commit):
    """The renames a later commit made in a marked function: {old: new} when the commit is a `[sym]` commit and the change is a
    consistent one-to-one rename of default names into names that are no default names, each the rename that commit recorded
    (review #2 of m7-retrolint1fix: the new name declared nowhere before it, and a file-scope old name declared nowhere after
    it, so a call moved to another existing symbol is no rename); else {} (whatever else changed shows in the final
    comparison)."""
    if old_def == new_def or not subject.startswith("[sym]"):
        return {}
    m = rename_map(old_def, new_def)
    if m is None or any(DEFAULT_NAME_RE.match(v) for v in m.values()):
        return {}
    for a, b in m.items():
        if declared_at(parent, old_path, old_text, b):
            return {}           # the new name stood for a symbol already: a swap, not a rename
        if declared_at(parent, old_path, old_text, a) and declared_at(commit, new_path, new_text, a):
            return {}           # a global whose old name is still declared: the call moved, the symbol was not renamed
    return m


@contextmanager
def cpp_tree(rev, path):
    """The source, headers and PS1 preprocessor command from the selected revision."""
    sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
    import configure

    with tempfile.TemporaryDirectory(prefix="fakematch-cpp-") as tmp:
        root = Path(tmp)
        archive = subprocess.check_output(["git", "archive", rev, "include", str(Path(path).parent),
                                           "config/compilers.yaml", "config/units.us.yaml"])
        subprocess.run(["tar", "-x", "-C", tmp], input=archive, check=True, capture_output=True)
        units = configure.load_yaml(root / "config/units.us.yaml")
        unit = units["overlays"] if unit_of(path) else units["units"][Path(path).parts[1]]
        compilers = configure.load_yaml(root / "config/compilers.yaml")
        compiler = configure.unit_compiler(compilers, unit["compiler"], path)
        flags = configure.cpp_flags(compiler, compiler["g"])
        yield root, [os.path.abspath(configure.CPP) if "/" in configure.CPP else configure.CPP, *flags]


@functools.lru_cache(maxsize=32)
def macro_context(rev, path, name):
    """The PS1 definition and the active macro definitions at its start on PS1 and PC, from this revision."""
    with cpp_tree(rev, path) as (root, ps1):
        pc_flags = [f for f in ps1[1:] if f not in ("-undef", "-nostdinc", "-DVERSION_US")]
        commands = (ps1, ["gcc", *pc_flags, "-DVERSION_PC", "-DNON_MATCHING"])
        bodies, macros = [], []
        for command in commands:
            pp = subprocess.run([*command, "-E", "-P", "-dD", path], cwd=root, check=True,
                                capture_output=True, text=True).stdout
            candidates = definitions(pp).get(name, [])
            if len(candidates) != 1:
                return None
            body, line, _ = candidates[0]
            if any(kind == "pp" for kind, _ in body):
                return None
            active = {}
            for row in pp.splitlines()[:line - 1]:
                if m := re.match(r"#define (\w+)(.*)", row):
                    active[m[1]] = m[2] if m[2].startswith("(") else None
                elif m := re.match(r"#undef (\w+)", row):
                    active.pop(m[1], None)
            bodies.append(body)
            macros.append(active)
        return bodies[0], *macros


def macro_swap(old_def, new_def, old_path, path, parent, commit, name):
    """Prove a change consists of function-like macro name substitutions with identical PS1 expansion."""
    if old_def is None or len(old_def) != len(new_def):
        return ()
    swaps = set()
    for i, (before, after) in enumerate(zip(old_def, new_def)):
        if before == after:
            continue
        if before[0] != "id" or after[0] != "id" or new_def[i + 1:i + 2] != [("op", "(")]:
            return ()
        swaps.add((before[1], after[1]))
    if not swaps:
        return ()
    try:
        before = macro_context(parent, old_path, name)
        after = macro_context(commit, path, name)
    except (KeyError, OSError, subprocess.CalledProcessError, SystemExit):
        return ()
    if not before or not after or before[0] != after[0]:
        return ()
    _, old_ps1, old_pc = before
    _, new_ps1, new_pc = after
    for old, new in swaps:
        definitions_at_swap = (old_ps1.get(old), old_pc.get(old), new_ps1.get(new), new_pc.get(new))
        if not all(definitions_at_swap) or old_ps1[old] == old_pc[old] or new_ps1[new] == new_pc[new]:
            return ()
    return sorted(swaps)


@functools.lru_cache(maxsize=128)
def header_edits(before, after):
    """Replaced declaration lines of modified shared headers, grouped by diff hunk."""
    edits = []
    for path in git_lines("diff", "--name-only", "--diff-filter=M", before, after, "--", "*.h"):
        rows = []
        for rev in (before, after):
            lines = "".join((" " + "\n" * m[0].count("\n")) if m.lastgroup == "com" else m[0]
                            for m in LEX_RE.finditer(git_show(rev, path)))
            rows.append([line.rstrip().removesuffix("\\").strip() for line in lines.splitlines()])
        old, new = rows
        for tag, i, j, k, l in difflib.SequenceMatcher(None, old, new, autojunk=False).get_opcodes():
            if tag != "equal":
                edits.append((path, old[i:j], new[k:l]))
    return edits


@functools.lru_cache(maxsize=32)
def rename_context(rev, path):
    import devicelint
    from xdeclcheck import decls

    with cpp_tree(rev, path) as (root, ps1):
        pp = subprocess.run([*ps1, "-E", path], cwd=root, text=True, capture_output=True, check=True).stdout
    headers = {os.path.normpath(p) for p in re.findall(r'^# \d+ "([^"]+\.h)"', pp, re.M)}
    code = re.sub(r"^#.*$", "", pp, flags=re.M)
    return headers, devicelint.type_table(code), devicelint.record_bodies(code), dict(decls(code))


def member_slots(ctx, table, member, other, prefix):
    """Find the record layouts for the member expression immediately before the edit.
    None: the access is not resolved (a chain this parse cannot read, a union, no layout). A set, possibly
    empty: the resolved slots of the field."""
    import devicelint as d

    # Read object/member chains with flat subscripts (`a->b[i].c`) using the function's own declarations.
    chain = re.search(r"\b([A-Za-z_]\w*(?: (?:\.|->) [A-Za-z_]\w*| \[(?: [^\[\]\s]+)* \])* (?:\.|->))$", prefix)
    if chain is None:
        return None
    _, tables, bodies, _ = ctx
    records, aliases, _ = tables
    owners = []
    if d.chain_shape(chain[1].replace(" ", "") + member, table, tables, owners) is None or not owners:
        return None
    owner, _ = owners[-1]
    if owner.is_union or member in owner.union_members:
        return None
    path = chain_layout(chain[1].replace(" ", "")[:-2 if chain[1].endswith("->") else -1], table, tables, bodies)
    if path is None:
        return None
    if other in owner:
        return set()
    slots = set()
    for record, fields in records.items():
        if fields is not owner:
            continue
        field = direct_member(record, member, bodies, aliases)
        if field is not None and field.type is not None:
            slots.add((record, field.off, field.size, owner.declared_types.get(member), owner[member], path))
    return slots or None


def direct_member(ty, name, bodies, aliases, depth=0):
    """The `LayoutField` of the member `name` declared in the record `ty` itself (a by-value record member is one field, never
    its flattened inner fields, which could share the name: renamefm1fix2 review P1), or None when it is not there or not sized."""
    import devicelint as d

    if depth > 8:
        return None
    if ty in bodies:
        layout = d._record_layout(*bodies[ty], bodies, aliases, 1, name=ty, direct=True)
        hits = [f for f in (layout[2] or ()) if f.name == name] if layout else []
        return hits[0] if len(hits) == 1 else None
    if ty in aliases and isinstance(aliases[ty][0], str) and not aliases[ty][1] and not aliases[ty][2]:
        return direct_member(aliases[ty][0], name, bodies, aliases, depth + 1)
    return None


def chain_layout(atom, table, tables, bodies):
    """The PS1 layout along an object chain (`actor->sub[i]`): for each member step its kind (`.` or `->`), the offset and size
    of the member it resolves to in the current step's record, for each subscript the element stride. Member spellings stay out
    (two renames along one access keep the path: renamefm1fix2 review P2). None when a step cannot be sized (an anonymous or
    opaque record, a nested struct member, a multi-dimensional array), so the access counts as unresolved (renamefm1fix review P2)."""
    import devicelint as d

    records, aliases, _ = tables
    m = d.CHAIN.fullmatch(atom)
    if m is None:
        return None
    path, prefix = [], m[1]
    for step in re.findall(r"\.\s*\w+|->\s*\w+|\[[^\]]*\]", m[2]):
        shape = d.chain_shape(prefix, table, tables)
        if shape is None:
            return None
        ty, npt, nd = shape
        if step.startswith("["):
            if nd > 1 or (nd == 0 and npt == 0):
                return None
            elem_ptr = npt if nd else npt - 1
            if elem_ptr:
                stride = 4
            else:
                layout = d._type_layout(ty, bodies, aliases) if isinstance(ty, str) else None
                if not layout or layout[0] is None:
                    return None
                stride = layout[0]
            path.append(("[]", stride))
        else:
            name = step.lstrip(".->").strip()
            field = direct_member(ty, name, bodies, aliases) if isinstance(ty, str) else None
            if field is None:
                return None
            path.append(("->" if step.startswith("->") else ".", field.off, field.size))
        prefix += step
    return tuple(path)


def body_rename_edits(old_def, new_def):
    """Yield the identifier substitutions, including the optional removal of a member's zero index."""
    from devicelint import c_int

    i = j = 0
    edits = []
    while i < len(old_def) and j < len(new_def):
        before, after = old_def[i], new_def[j]
        if before == after:
            i, j = i + 1, j + 1
            continue
        if before[0] != "id" or after[0] != "id" or {before[1], after[1]} & FIXED_IDS:
            return ()
        member = i > 0 and old_def[i - 1][1] in (".", "->")
        suffix = old_def[i + 1:i + 4]
        collapse = (member and len(suffix) == 3 and suffix[0] == ("op", "[") and suffix[1][0] == "num"
                    and c_int(suffix[1][1]) == 0 and suffix[2] == ("op", "]")
                    and new_def[j + 1:j + 2] != [("op", "[")])
        edits.append((i, j, before[1], after[1], member, collapse))
        i, j = i + (4 if collapse else 1), j + 1
    return edits if i == len(old_def) and j == len(new_def) else ()


def header_declaration_pairs(hunks, old, new, collapse):
    """Pair declarations in a changed header with identical tokens around the renamed identifier."""
    from devicelint import c_int

    for path, removed, added in hunks:
        new_lines = {tuple((k, t) for k, t, _ in tokens(line)) for line in added if new in line}
        for line in removed:
            if old not in line or not line.endswith((";", "{")):
                continue
            raw = [(k, t) for k, t, _ in tokens(line)]
            replaced = [(k, new if (k, t) == ("id", old) else t) for k, t in raw]
            if raw == replaced:
                continue
            if collapse:
                i = replaced.index(("id", new)) + 1
                suffix = replaced[i:i + 3]
                if (len(suffix) != 3 or suffix[0] != ("op", "[") or suffix[1][0] != "num"
                        or c_int(suffix[1][1]) != 1 or suffix[2] != ("op", "]")):
                    continue
                del replaced[i:i + 3]
            if tuple(replaced) in new_lines:
                yield path, line


def rename_scopes(old_path, path, before, commit, old, name):
    """The preprocessed contexts and the function scopes on both sides of an edit, or None."""
    import devicelint as d

    try:
        contexts = rename_context(before, old_path), rename_context(commit, path)
    except (KeyError, OSError, subprocess.CalledProcessError, SystemExit):
        return None
    scopes = []
    for rev, source, func in ((before, old_path, old), (commit, path, name)):
        src = d.Src(git_show(rev, source) or "")
        if func not in src.funcs:
            return None
        scopes.append(d.fn_scope(d.Fn(src, func, {})))
    return contexts, scopes


def edit_slots(contexts, scopes, old_def, new_def, edit):
    """The old and new slots of one member rename (None for a side that does not resolve)."""
    i, j, a, b, _, collapse = edit
    old_slots, new_slots = (
        member_slots(ctx, scope, field, other, " ".join(t for _, t in body[:index]))
        for ctx, scope, body, index, field, other in
        ((contexts[0], scopes[0], old_def, i, a, b), (contexts[1], scopes[1], new_def, j, b, a))
    )
    if collapse and old_slots is not None:
        old_slots = {(*key, (ty, ptr, 0), path) for *key, (ty, ptr, dims), path in old_slots if dims == 1}
    return old_slots, new_slots


def member_layout_refuted(old_def, new_def, old_path, path, before, commit, old, name, edits):
    """True when a member rename resolves on both sides to slots that differ (a layout change, not a rename)."""
    resolved = rename_scopes(old_path, path, before, commit, old, name)
    if resolved is None:
        return False
    contexts, scopes = resolved
    for edit in edits:
        old_slots, new_slots = edit_slots(contexts, scopes, old_def, new_def, edit)
        if old_slots is not None and new_slots is not None and not old_slots & new_slots:
            return True
    return False


def shared_header_renames(old_def, new_def, old_path, path, before, commit, old, name):
    """Prove every edit through an active shared declaration, and check the layout of renamed fields."""
    import devicelint as d
    from xdeclcheck import decls

    if old_def is None:
        return ()
    edits = body_rename_edits(old_def, new_def)
    if not edits:
        return ()
    hunks = header_edits(before, commit)
    evidence = {(a, b, collapse): list(header_declaration_pairs(hunks, a, b, collapse))
                for _, _, a, b, _, collapse in edits}
    if not all(evidence.values()):
        return ()
    resolved = rename_scopes(old_path, path, before, commit, old, name)
    if resolved is None:
        return ()
    contexts, scopes = resolved
    explained = set()
    for i, j, a, b, member, collapse in edits:
        candidates = [(p, line) for p, line in evidence[a, b, collapse]
                      if all(p in ctx[0] for ctx in contexts)]
        if not candidates:
            return ()
        if member:
            old_slots, new_slots = edit_slots(contexts, scopes, old_def, new_def, (i, j, a, b, member, collapse))
            if old_slots is None or new_slots is None or not old_slots & new_slots:
                return ()
        else:
            if any(a in scope or b in scope for scope in scopes):
                return ()
            (_, (old_records, old_types, _), _, old_symbols), (_, (new_records, new_types, _), _, new_symbols) = contexts
            old_type, new_type = old_records.keys() | old_types.keys(), new_records.keys() | new_types.keys()
            is_type = (a in old_type - new_type and b in new_type - old_type
                       and any(line.startswith(("typedef ", "struct ", "union ", "}")) for _, line in candidates))
            is_symbol = (a in old_symbols.keys() - new_symbols.keys() and b in new_symbols.keys() - old_symbols.keys()
                         and old_symbols[a] == new_symbols[b] and any(a in dict(decls(line)) for _, line in candidates))
            if not (is_type or is_symbol):
                return ()
        explained.add((a + ("[0]" if collapse else ""), b, candidates[0][0]))
    return sorted(explained)


def body_change(subject, old_def, new_def, old_text, text, old_path, path, parent, commit, old, name, base):
    if old_def == new_def:
        return {}, None
    # The simplified path history spans any header-only commits between source edits.
    # For an edit in the reviewed range, start no earlier than its base.
    before = parent
    if (base and git_show(base, old_path) == old_text
            and is_ancestor(parent, base) and is_ancestor(base, commit) and base != commit):
        before = base
    shared = shared_header_renames(old_def, new_def, old_path, path, before, commit, old, name)
    if shared:
        names = ", ".join(f"{a} -> {b} ({header})" for a, b, header in shared)
        return {}, (old_def, new_def, f"shared-header rename at {commit[:12]}: {names}")
    renames = sym_renames(subject, old_def, new_def, old_text, text, old_path, path, parent, commit)
    if renames:
        member_edits = [edit for edit in body_rename_edits(old_def, new_def) if edit[4]]
        if member_edits:
            # A shared-header member edit must not fail its layout check, even on a [sym] commit. An access
            # the check cannot resolve (`(*p).f`, `get()->f`) keeps the [sym] renames, as before.
            changed_ids = {t for _, removed, added in header_edits(before, commit)
                           for line in removed + added for k, t, _ in tokens(line) if k == "id"}
            touched = [e for e in member_edits if e[2] in changed_ids or e[3] in changed_ids]
            if touched and member_layout_refuted(old_def, new_def, old_path, path, before, commit, old, name, touched):
                return {}, None
    if renames or old != name:
        return renames, None
    # The path history skips commits that only changed headers. Use the real parent on the selected lineage.
    parents = git_lines("rev-parse", f"{commit}^@")
    candidates = [p for p in parents if git_show(p, old_path) == old_text and is_ancestor(parent, p)]
    if len(candidates) != 1:
        return {}, None
    swaps = macro_swap(old_def, new_def, old_path, path, candidates[0], commit, name)
    names = ", ".join(f"{a} -> {b}" for a, b in swaps)
    return {}, (old_def, new_def, f"PC macro swap at {commit[:12]}: {names} (identical PS1 preprocessed tokens)") if swaps else None


@functools.lru_cache(maxsize=1024)
def is_ancestor(before, after):
    return subprocess.run(["git", "merge-base", "--is-ancestor", before, after]).returncode == 0


def promotion_finding(func, final, c, opath, old, old_def, changes, name, promoted, edited, notices):
    """Compare the FUNCTIONAL definition at c's parent with the promotion at c.
    An edited marker permits changes in c. After c, the promoted definition must remain identical
    with the later [sym] renames applied oldest first."""
    where = f"{opath} at {c[:12]}^" + (f", then named {old}" if old != func else "")
    if old_def is None:
        return [f"{func}: FAKEMATCH promoted from INCLUDE_ASM ({where}; promoted in {c[:12]}): a FAKEMATCH requires a FUNCTIONAL body"]
    want = [(k, name if (k == "id" and t == old) else t) for k, t in old_def]     # the promotion may name the function
    if want != promoted and not edited:
        i, was, now = first_difference(want, promoted)
        return [f"{func}: FAKEMATCH body differs from the FUNCTIONAL body it replaced ({where}; promoted in {c[:12]}): `{was}` "
                f"-> `{now}`; only the wrapper, the marker and comments may change"]
    want = promoted
    accepted = []
    for renames, rewrite in reversed(changes):
        if renames:
            want = [(k, renames.get(t, t) if k == "id" else t) for k, t in want]
        if rewrite and want == rewrite[0]:
            _, want, note = rewrite
            accepted.append(f"{func}: {note}")
    if want == final:
        if notices is not None:
            notices.extend(accepted)
        return []
    i, was, now = first_difference(want, final)
    return [f"{func}: FAKEMATCH body differs from the body promoted in {c[:12]} ({where}): `{was}` -> `{now}`; after the "
            "promotion only comments, verified PC macro swaps, shared-header renames and [sym] default-name renames may change"]


def body_findings(path, func, text, rev, hops=8, notices=None, base=None):
    """[message] for a marked function whose definition is not the FUNCTIONAL one it replaced. Walks the history of `path` back
    from `rev` commit by commit down to the promotion, finding the function in each parent by name or by its place (predecessor),
    and keeping the renames of [sym] commits (sym_renames); a function that moved files (a unit split) is followed to the file of
    the commit's parent that held it. `text` is `path` at `rev`."""
    cur = pick_definition(definitions(text), func)
    if cur is None:
        return []
    final, name, changes = cur[0], func, []
    edited = edited_marker(text, func)
    for _ in range(hops):
        graph = file_graph(rev, path)
        c = next(iter(graph), None)
        while c is not None:
            parents, subject = graph[c]
            text_c = git_show(c, path)
            d = pick_definition(definitions(text_c or ""), name)
            if d is None:
                return [f"{func}: FAKEMATCH lineage unresolved: {name} not in {path} at {c[:12]}"]
            chosen = None
            for p in parents:
                old_text = git_show(p, path)
                pred = predecessor(name, text_c, old_text)
                if pred is None:
                    continue
                if pred[0] == name and pred[1] == d[0] and pred[2]:
                    chosen = (p, pred, old_text)
                    break
                chosen = chosen or (p, pred, old_text)
            if chosen is None:
                break           # not in this file before c: created here, or moved in from another file
            p, (old, old_def, old_marked), old_text = chosen
            if not old_marked:
                return promotion_finding(func, final, c, path, old, old_def, changes, name, d[0],
                                         edited and edited_marker(text_c, name), notices)
            changes.append(body_change(subject, old_def, d[0], old_text, text_c, path, path, p, c, old, name, base))
            name, c = old, p
        if c is None:
            return []
        # c brought the function into `path`: find it in c's parent (git's rename/copy source of the file, then any file that names it)
        parent = git_lines("rev-parse", "--verify", "-q", f"{c}^")
        if not parent:
            return []           # a history that starts marked (the root commit): no earlier version to compare with
        cands = [ln.split("\t")[1] for ln in git_lines("diff", "--name-status", "-M", "-C", parent[0], c, "--", *SOURCE_DIRS)
                 if ln[:1] in "RC" and ln.split("\t")[-1] == path]
        cands += [h.split(":", 1)[1] for h in git_lines("grep", "-l", "-w", "-e", name, parent[0], "--", *SOURCE_DIRS)]
        found = None
        for q in cands:
            if q.endswith(".c") and q != path:
                pred = predecessor(name, text_c, git_show(parent[0], q))
                if pred is not None:
                    found = (q, pred)
                    break
        if found is None:
            return [f"{func}: FAKEMATCH lineage unresolved: {name} appears in {path} at {c[:12]} and no file of its parent "
                    "holds it"]
        q, (old, old_def, old_marked) = found
        if not old_marked:
            return promotion_finding(func, final, c, q, old, old_def, changes, name, d[0],
                                     edited and edited_marker(text_c, name), notices)
        changes.append(body_change(graph[c][1], old_def, d[0], git_show(parent[0], q), text_c, q, path,
                                   parent[0], c, old, name, base))
        rev, path, name = parent[0], q, old
    return [f"{func}: FAKEMATCH lineage unresolved: more than {hops} file moves"]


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
        bases = git_lines("rev-parse", "--verify", f"{args.range}^{{commit}}")
        if not bases:
            print(f"fakematch: invalid range base: {args.range}", file=sys.stderr)
            return 2
        base = bases[0]
        head = args.head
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
    if not args.range:
        print("body check: range mode only; docs/lane-rules.md", file=sys.stderr)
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
        for func in sorted(funcs) if args.range else ():
            # The promoted body is the FUNCTIONAL body it replaced (the history of HEAD; range mode only, orchestrator 2026-11-17).
            notices = []
            for msg in body_findings(p, func, text, head, notices=notices, base=base):
                print(f"{p}: {msg}")
                total += 1
            for msg in notices:
                print(f"{p}: {msg}")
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
