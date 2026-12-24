#!/usr/bin/env python3
"""xdeclcheck.py --base A [--head B] : the range rule below (B defaults to HEAD), with namepreflight's rename mapping:
                                 unchanged declaration shapes print as inherited and do not fail; conflicts must share their original BASE name.
                                 Also includes extentlint's declaration checks.
   xdeclcheck.py --range A B    : the cross-file declaration rule over every .c file under src/ that changed between the commits A and B: its changed or
                                 added file-scope declarations against the other *.c files of the same directory, in B. Reads everything from git (any checkout
                                 that has both commits). Exit 0 clean, 1 conflicts, 2 usage or setup error.
   xdeclcheck.py ORIG NEW OTHERDIR : the same for one file (the swarm's call): cross-file declaration rule for an overlay split into several translation units.
   xdeclcheck.py --all [--no-pc] [--summary] [--allow FILE] [-j N] [--root DIR] : the whole tree, every function declaration (file or block scope, in src/ or a header)
                                 against the real signature of the function it names, in its link scope. See "--all" below. Exit 0 clean, 1 mismatches, 2 setup error.

Every file-scope declaration or definition in NEW that is not in ORIG (a changed or added line) is compared with the declarations and
definitions of the same name in the *.c files of OTHERDIR (the other files of the same overlay). One global must be declared the same way
everywhere: same type, array or not (an unsized `[]` matches any bound), and a function with the same prototype (`()` matches any).
Prints one line per conflict and exits 1. A conflict listed in config/xdecl_exceptions.yaml (a global and the files that may disagree on it, with the
reason) prints as `XDECL-OK (exception: reason)` and does not fail; anything unlisted still does. Text level (column-0 lines): `extern T D_x[...];`, `T func_x(args);`, `T func_x(args) {`.
For externs with a trailing `__asm__("symbol")` label, compare the C declarations by their C identifiers.
Run it as `.venv/bin/python tools/xdeclcheck.py ...` (PyYAML for the exception list)."""
import functools, re, subprocess, sys
from pathlib import Path

import gitrec

QUAL = {"extern", "static", "register"}
KW = {"return", "else", "if", "while", "for", "switch", "case", "do", "sizeof", "goto", "break", "continue", "typedef"}
VAR = re.compile(r"^extern\s+([^;(){}=]*);", re.M)
DECLR = re.compile(r"^((?:\*\s*)*)([A-Za-z_]\w*)\s*((?:\[[^\]]*\]\s*)*)$")                     # one declarator: stars, name, dims
HEAD = re.compile(r"^(.*?)\b([A-Za-z_]\w*)\s*((?:\[[^\]]*\]\s*)*)$", re.S)               # the first one, behind the base type
CONFIG = "config/xdecl_exceptions.yaml"
FUN = re.compile(r"^(?:extern\s+)?([A-Za-z_][^;(){}=:]*?)\b(?!(?:if|for|while|switch|return|sizeof|else|do)\b)([A-Za-z_]\w*)\s*\((?!\s*\*)([^;{}]*)\)\s*(;|\{|$)", re.M)     # not `T (*name)(...)`
ASM_LABEL = re.compile(r'^([ \t]*extern[ \t]+[^;(){}=\n]+?)[ \t]+__asm__[ \t]*\([ \t]*"[A-Za-z_]\w*"[ \t]*\)(?=[ \t]*;)', re.M)


def without_asm_labels(text):
    """An extern's linker label leaves its C name, type and dimensions intact."""
    return ASM_LABEL.sub(r"\1", text)


def split_prototypes(text):
    """Prototype line pairs that cannot coexist in one build of a two-arm PS1-exact function."""
    if "PS1EXACT" not in text:
        return {}
    import fakematch
    groups = [g for _, name, _, _, g in fakematch.ps1exact_markers(text) if name and g]
    sites = {}
    for number, line in enumerate(without_asm_labels(text).splitlines(), 1):
        m = FUN.match(line.lstrip())
        if m and m[4] == ";":
            sites.setdefault(m[2], []).append(number)
    return {name: lines for name, lines in sites.items() if len(lines) == 2
            and any(start < lines[0] < middle < lines[1] < end for start, middle, end in groups)}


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
    text = without_asm_labels(text)
    out = set()
    for m in VAR.finditer(text):
        if "static" in m.group(1).split():
            continue                                             # internal linkage: not one global across files
        first, *rest = m.group(1).split(",")                     # `extern T a, b[2], *c;`: every name is a declaration
        h = HEAD.match(first.strip())
        if not h:
            continue
        base = re.sub(r"[\s*]+$", "", h.group(1))               # the type words; the first declarator's stars stay with `h.group(1)`
        stars = h.group(1)[len(base):]
        for typ, name, dm in [(base + " " + stars, h.group(2), h.group(3))] + [
                (base + " " + d.group(1), d.group(2), d.group(3)) for d in (DECLR.match(r.strip()) for r in rest) if d]:
            dims = tuple(x.strip("[] \t\n") for x in re.findall(r"\[[^\]]*\]", dm))
            out.add((name, ("v", ntype(typ), dims)))
    for m in FUN.finditer(text):
        if "static" in m.group(1).split():
            continue                                             # a file-local helper: its name may differ in type from another file's
        if KW & set(re.findall(r"\w+", m.group(1))):            # statements and typedefs do not declare globals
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


def load_exceptions(text):
    """[(globals set, files list, reason)] from the text of config/xdecl_exceptions.yaml (empty or absent: none)."""
    import yaml
    data = yaml.safe_load(text) if text else None
    return [(set(e["globals"]), list(e["files"]), str(e["reason"]).strip()) for e in (data or {}).get("exceptions", [])]


def excused(name, here, there, exceptions):
    """The reason when the pair of files (`here` judged, `there` the other) is listed for the global `name`, else None. Both are repo-relative
    identities (`repo_ident`) and match a listed file exactly: a same-named file of an unlisted overlay is not excused; an unknown identity (None) never is."""
    for names, files, reason in exceptions or []:
        if name in names and here in files and there in files:
            return reason
    return None


def repo_ident(path):
    """The repo-relative identity of a file ('src/ovl/st12/gate_entry_scene_and_tile_cubes.c'): the path from its last `src` directory on, else None (a scratch file)."""
    parts = Path(path).resolve().parts
    if "src" not in parts:
        return None
    return "/".join(parts[len(parts) - 1 - parts[::-1].index("src"):])


def conflict_records(old, new, theirs_files, funcs_only=False, names=None, here=None, exceptions=None):
    """Records for declarations of `new` absent from `old` that disagree with another file's: `theirs_files` is [(name, text)].
    `funcs_only`: only the functions of `new` are judged, against the functions of the others (main's and the headers' globals are viewed as
    different types in different places on purpose, an address read as an array here and a scalar there; a function has one signature);
    `names`, if given, limits the judged names. `here` (the judged file) and `exceptions` (`load_exceptions`): a conflict between two listed files over
    a listed global is reported as `XDECL-OK (exception: reason) ...` instead of `XDECL ...`."""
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
                why = excused(name, here, fn, exceptions)
                out.append((name, form, oform, fn, why))
    return out


def conflict_line(record):
    name, form, oform, fn, why = record
    tag = f"XDECL-OK (exception: {why})" if why else "XDECL"
    return f"{tag} {name}: `{show(name, form)}` here, `{show(name, oform)}` in {fn}: one declaration per global across the overlay's files"


def conflicts(*args, **kwargs):
    return [conflict_line(r) for r in conflict_records(*args, **kwargs)]


def git(*args):
    r = subprocess.run(["git", *args], capture_output=True, text=True)
    if r.returncode:
        raise RuntimeError(f"git {' '.join(args)}: {r.stderr.strip() or 'exit ' + str(r.returncode)}")
    return r.stdout


_GLOBAL = {}


def global_sources(b, p, read=git):
    """([(name, text)], {function names}) a changed file `p` is also compared with, in B (functions only, see `conflicts`): the definitions of
    `src/main/*.c` and the declarations of `include/**/*.h` except `include/ovl/` (an overlay's own declarations: overlays share addresses). Only
    the functions that main defines count: an overlay function at the address of another overlay's is a different function. Overlays redeclare
    main's functions as a matter of course, so only a signature that disagrees is a conflict. Files outside `src/ovl/` are not compared."""
    if not p.startswith("src/ovl/"):
        return [], set()
    if b not in _GLOBAL:
        mains = [(s, read("show", f"{b}:{s}")) for s in read("ls-tree", "--name-only", b, "src/main/").split() if s.endswith(".c")]
        heads = [(s, read("show", f"{b}:{s}")) for s in read("ls-tree", "-r", "--name-only", b, "include/").split()
                 if s.endswith(".h") and not s.startswith("include/ovl/")]
        names = {n for _, t in mains for n, form in decls(t) if form[0] == "f"}
        _GLOBAL[b] = (mains + heads, names)
    return _GLOBAL[b]


def rename_steps(a, b):
    """Per-file identifier substitutions, discovered by namepreflight, in commit order.

    Keep its path scope and undo handling; never infer a rename from declaration shapes.
    Ambiguous many-to-one / one-to-many pairs cannot establish inheritance.
    """
    import namepreflight
    repo = Path(git("rev-parse", "--show-toplevel").strip())
    try:
        # A merge's first-parent delta is exactly what arrived on this lane.
        # Include it once, rather than replaying both sides of the DAG.
        commits = git("rev-list", "--first-parent", "--reverse", f"{a}..{b}").split()
        manifest = namepreflight.manifest_renames(repo, a, b, commits)
        known = {(e["old"], e["new"]) for e in manifest}
        steps, origins = {}, {}
        for commit in commits:
            per_file, moved = namepreflight.commit_renames(repo, commit, known)
            prior = {new: steps.get(old, []) for new, old in moved.items()}
            paths = {new: origins.get(old, old) for new, old in moved.items()}
            for old in moved.values():
                steps.pop(old, None)
                origins.pop(old, None)
            steps.update(prior)
            origins.update(paths)
            for path, pairs in per_file.items():
                known.update(pairs)
                forward, reverse = {}, {}
                for old, new in pairs:
                    forward.setdefault(old, set()).add(new)
                    reverse.setdefault(new, set()).add(old)
                mapping = {old: new for old, new in pairs if len(forward[old]) == len(reverse[new]) == 1}
                steps.setdefault(path, []).append(mapping)
        return steps, origins
    except namepreflight.Error as e:
        raise RuntimeError(str(e)) from e


def renamed(text, steps):
    for mapping in steps:
        text = re.sub(r"\b[A-Za-z_]\w*\b", lambda m: mapping.get(m[0], m[0]), text)
    return text


def declaration_origins(text, steps):
    """Renamed declaration -> its original identities, before any globals were merged."""
    origins = {}
    for name, form in decls(text):
        tail = None if form[2] is None else tuple(renamed(t, steps) for t in form[2])
        mapped = (renamed(name, steps), (form[0], renamed(form[1], steps), tail))
        origins.setdefault(mapped, set()).add((name, form))
    return origins


def declaration_text(text):
    """Only declarations, preserving line numbers; no function bodies or includes for extentlint to inspect."""
    text = re.sub(r"^[ \t]+", "", without_asm_labels(text), flags=re.M)
    keep = list(re.sub(r"[^\n]", " ", text))
    for m in list(VAR.finditer(text)) + [m for m in FUN.finditer(text) if m[4] == ";"]:
        keep[m.start():m.end()] = m[0]
    return "".join(keep)


def declaration_counts(text):
    """Retain duplicate occurrences as well as their shapes (decls itself is a set)."""
    from collections import Counter
    text = re.sub(r"^[ \t]+", "", without_asm_labels(text), flags=re.M)
    counts = Counter()
    for m in list(VAR.finditer(text)) + [m for m in FUN.finditer(text) if m[4] == ";"]:
        counts.update(decls(m[0]))
    return counts


def inherited_declaration_names(old, new, steps=()):
    """Names whose declaration shapes and occurrence counts already existed in renamed BASE text.

    Include definition signatures: an old `f()` declaration does not excuse a new
    check-10 mismatch when this range first gives its definition parameters.
    """
    original_names = {}
    for name, _ in declaration_counts(old):
        original_names.setdefault(renamed(name, steps), set()).add(name)
    old = renamed(old, steps)
    prior, current = declaration_counts(old), declaration_counts(new)
    old_forms, new_forms = decls(old), decls(new)
    # Moving the two declarations into the same build can leave shapes and counts unchanged.
    unpaired = split_prototypes(old).keys() - split_prototypes(new).keys()
    names = {name for name, _ in current}
    return {name for name in names
            if name not in unpaired and len(original_names.get(name, ())) == 1
            and all(n <= prior[d] for d, n in current.items() if d[0] == name)
            and {d for d in new_forms if d[0] == name} <= old_forms}


def declaration_hit_name(hit):
    """The declaration checks' name; a body finding with the same prefix never qualifies."""
    name, _, why = hit.partition(": ")
    if (why.startswith(("declared without parameters `", "declared again `"))
            or re.match(r"declared \d+ times \(lines ", why)
            or why.startswith(f"declared `{name}()` (no prototype) but defined with parameters:")):
        return name
    return None


def declaration_lints(old, new, path):
    import extentlint
    return extentlint.lint(old, new, funcs=(), overlay=path.startswith("src/ovl/"), path=path, declarations_only=True)


def main_range(a, b, baseline=False, only=None):
    """The range rule; `only` limits the judged files (tools/stagedlint.py)."""
    try:
        a, b = (git("rev-parse", "--verify", "--quiet", c + "^{commit}").strip() for c in (a, b))
        read = functools.lru_cache(maxsize=None)(git)       # immutable blobs/trees: read each sibling once
        steps, origins = rename_steps(a, b) if baseline else ({}, {})
        from rangebase import comparison_base
        a = comparison_base(".", a, b)
        names = set()
        moved = {}
        for c in gitrec.name_status(git("diff", "--name-status", "-z", "-M", "--diff-filter=AMR", a, b, "--", "src", "include")):
            if c.status == "R":
                moved[c.new] = c.old
            if c.new.startswith("src/") and c.new.endswith(".c"):
                names.add(c.new)

        import filecut
        cuts = filecut.cut_texts(read, a, b)              # a file cut out of another: compared with what it was there

        @functools.lru_cache(maxsize=None)
        def old_text(path):
            if path in cuts:
                return cuts[path][1]
            try:
                return read("show", f"{a}:{origins.get(path, moved.get(path, path))}")
            except RuntimeError:
                return ""                                # a new file: every declaration counts

        def file_steps(path):
            return (steps.get(cuts[path][0], []) if path in cuts else []) + steps.get(path, [])

        @functools.lru_cache(maxsize=None)
        def prior_decls(path):
            return declaration_origins(old_text(path), file_steps(path))

        bad = inherited_count = 0
        try:
            exceptions = load_exceptions(read("show", f"{b}:{CONFIG}"))
        except RuntimeError:
            exceptions = []                                   # no list at B: nothing is excused
        for p in sorted(names if only is None else names & set(only)):
            d = p.rsplit("/", 1)[0]
            old = old_text(p)
            sibs = [s for s in read("ls-tree", "--name-only", b, d + "/").split() if s.endswith(".c") and s != p]
            others = [(s, read("show", f"{b}:{s}")) for s in sibs]
            new = read("show", f"{b}:{p}")
            gfiles, gnames = global_sources(b, p, read)
            records = conflict_records(old, new, others, here=p, exceptions=exceptions)
            records += conflict_records(old, new, gfiles, funcs_only=True, names=gnames)
            for record in records:
                name, form, oform, peer, why = record
                inherited = baseline and any(
                    original == other and not compatible(shape, oshape)
                    for original, shape in prior_decls(p).get((name, form), ())
                    for other, oshape in prior_decls(peer).get((name, oform), ()))
                inherited_count += bool(inherited)
                bad += not inherited and not why
                print(f"{'inherited: ' if inherited else ''}{p}: {conflict_line(record)}")
            if baseline:
                inherited_names = inherited_declaration_names(old, new, file_steps(p))
                for hit in declaration_lints(old, new, p):
                    inherited = declaration_hit_name(hit) in inherited_names
                    inherited_count += inherited
                    bad += not inherited
                    print(f"{'inherited: ' if inherited else ''}LINT {p}: {hit}")
    except RuntimeError as e:
        print(f"xdeclcheck {'--base' if baseline else '--range'}: {e}", file=sys.stderr)
        return 2
    if baseline:
        print(f"xdeclcheck --base: {bad} new finding(s), {inherited_count} inherited")
    return 1 if bad else 0


# --- --all: every function declaration in the tree against its function's real signature --------------------------
#
# --range only judges declarations a range changes, so an old wrong prototype is never seen (m7-pcplay3 P8: st02 declared
# `void Actor_pose_build_yxz(s32)` while main defines it on `u8 *`; the PC passed a truncated pointer). --all judges every one.
# Link scopes: main (src/main/, and src/pc/ for the names main defines or a header outside include/ovl/ declares), each
# overlay (src/ovl/<id>/: the names it defines or splices with INCLUDE_ASM; any other name main defines is main's), LOGO,
# and the port's own functions (src/pc/; `<id>__name` and `__real_`/`__wrap_` names map to the overlay's or main's name;
# an overlay's function under its plain name in src/pc/ is skipped). The reference: the C definition (FUNCTIONAL bodies
# count: the units are compiled as pc-check does, -DNON_MATCHING -DM2CTX); without one, the header declarations; without
# those, the most common declaration; an old-style (K&R) definition's narrow parameters count as promoted (int, double), the
# types its callers pass. `static` functions are skipped (one unit: gcc sees every use). Classes: crash =
# PTRINT (a pointer against an integer: truncation or a PS1 address used as a host pointer on x86-64); value = COUNT,
# RET (void against a value), WIDTH, SIGN, FLOAT, AGG; type = anything else. A `()` declaration matches any arguments.
# Output `<file>:<line>: XDECL-ALL <crash|value|type> [CLASSES] <name> (<scope>): `<declared>` here, `<real>` at <file>:<line>
# (definition|header|majority declaration|other declaration)`, then one summary line. src/pc/ needs build/pc/build.ninja
# (its units are compiled with the PC build's own commands): without it, or when `ninja -t commands` fails or lists no
# src/pc/ unit, --all is a setup error (exit 2); --no-pc skips src/pc/ on purpose. `--allow FILE` (make pc-check:
# config/xdecl_allow.txt) lists known sites as `<file> <name> <CLASSES>  # reason`: such a site prints as XDECL-ALLOWED
# and does not fail; an entry no site uses prints a note (remove it).
#
# Each unit is compiled with the host gcc's `-fsyntax-only -aux-info FILE -save-temps`: gcc then lists every function
# declaration and definition the unit sees, block-scope ones included, with its source file and line, as the compiler
# parsed it (macros, `#if` and includes exact), and keeps the unit's preprocessed text. The type names stay as written, so
# each declaration's typedefs are read from its own unit's preprocessed text (the tree's files only; the host's own
# typedefs come from HOST_TYPES): file-scope ones for the whole unit, a block-scope one from its `;` to the `}` that closes
# its block, by position in the preprocessed text (a declaration's position: its name on the line gcc gives, so two
# declarations on one line, or one after a `}` on its line, keep their order; see Positions). Every
# parameter and return type is reduced to its class on the PC in that context (x86-64, -funsigned-char): integer (width,
# sign), pointer, float, void, aggregate, before declarations from different units are compared. Pointee types are not
# compared (any pointer passes as a pointer). gcc runs niced, at most 16 at once.

AUX = re.compile(r"^/\* (?P<file>[^:]+):(?P<line>\d+):(?P<style>[NOI])(?P<kind>[CF]) \*/ (?P<decl>.*?);(?: /\*.*\*/)?$")
FIRST_CALL = re.compile(r"([A-Za-z_]\w*) \((?!\*)")             # the name: `void (*f (u32)) (void)` names f, not void
PC_NAME = re.compile(r"^(?:__real_|__wrap_)?(?:(?P<ovl>st[0-9a-f]{2}|shl_[0-9a-f]{2}|support)__)?(?P<name>[A-Za-z_]\w*)$")
OVL_ADDR = re.compile(r"^(?:func|D)_80(?:0[CDEF]|1[0-9A-F])[0-9A-F]{4}$")         # the overlay windows' addresses
INCLUDE_ASM = re.compile(r"INCLUDE_ASM\s*\(\s*\"[^\"]*\"\s*,\s*([A-Za-z_]\w*)\s*\)")
TYPE_QUAL = {"const", "volatile", "register", "restrict", "__restrict", "__restrict__", "extern", "static", "inline",
             "__inline", "__inline__", "__extension__", "signed_", "__const"}
INT_WORDS = {"char", "short", "int", "long", "signed", "unsigned", "_Bool", "__signed__"}
HOST_TYPES = {                                    # the host libc's typedefs the tree's code names (x86-64)
    "int8_t": ("i", 8, "s"), "uint8_t": ("i", 8, "u"), "int16_t": ("i", 16, "s"), "uint16_t": ("i", 16, "u"),
    "int32_t": ("i", 32, "s"), "uint32_t": ("i", 32, "u"), "int64_t": ("i", 64, "s"), "uint64_t": ("i", 64, "u"),
    "intptr_t": ("i", 64, "s"), "uintptr_t": ("i", 64, "u"), "size_t": ("i", 64, "u"), "ssize_t": ("i", 64, "s"),
    "ptrdiff_t": ("i", 64, "s"), "bool": ("i", 8, "u"), "va_list": ("p",), "__builtin_va_list": ("p",),
    "__gnuc_va_list": ("p",), "FILE": ("agg", "FILE"), "time_t": ("i", 64, "s"), "off_t": ("i", 64, "s"),
}
CRASH = {"PTRINT"}                                # a pointer passed or returned as an integer (or back): truncation on x86-64
VALUE = {"COUNT", "RET", "WIDTH", "SIGN", "FLOAT", "AGG"}


def int_class(words):
    """(kind, width, sign) of the base type words of a C integer, float or void type (x86-64, -funsigned-char)."""
    if "void" in words:
        return ("void",)
    if "float" in words or "double" in words:
        return ("f", 64 if "double" in words else 32)
    if "_Bool" in words:
        return ("i", 8, "u")
    longs = words.count("long")
    width = 8 if "char" in words else 16 if "short" in words else 64 if longs >= 2 else "L" if longs else 32
    sign = "u" if "unsigned" in words or (width == 8 and "signed" not in words) else "s"
    return ("i", width, sign)


def strip_c(text):
    """`text` with its comments, strings and preprocessor lines blanked (the typedef reader's input)."""
    text = re.sub(r"/\*.*?\*/|//[^\n]*|\"(?:\\.|[^\"\\\n])*\"|'(?:\\.|[^'\\\n])*'", " ", text, flags=re.S)
    return re.sub(r"^\s*#.*?(?<!\\)$", " ", text, flags=re.M | re.S)


def typedef_statements(code):
    """(start, end, body) of every `typedef ... ;` in comment- and string-free C text (end: the `;`)."""
    for m in re.finditer(r"\btypedef\b", code):
        s, j = m.end(), code.find(";", m.end())
        while j != -1 and code.count("{", s, j) != code.count("}", s, j):
            j = code.find(";", j + 1)
        j = len(code) if j == -1 else j
        yield m.start(), j, code[s:j].strip()


@functools.lru_cache(maxsize=None)
def typedef_entries(body):
    """((name, raw definition), ...) of one typedef's body: ('base', words) or ('res', class) or ('p',) or ('fn',).
    Cached by text: the same header typedef reaches most units."""
    out = []
    if "{" in body:
        head, tail = body[:body.index("{")], body[body.rindex("}") + 1:]
        hw = re.findall(r"\w+", head)
        base = ("i", 32, "s") if hw[:1] == ["enum"] else ("agg", hw[1] if len(hw) > 1 else "anon")
        for part in tail.split(","):
            nm = re.findall(r"[A-Za-z_]\w*", part)
            if nm:
                out.append((nm[-1], ("p",) if "*" in part or "[" in part else ("res", base)))
        return tuple(out)
    if "(" in body:                               # a function or function-pointer type
        fp = re.search(r"\(\s*\*\s*([A-Za-z_]\w*)\s*\)", body)
        fn = re.search(r"([A-Za-z_]\w*)\s*\(", body)
        if fp:
            out.append((fp.group(1), ("p",)))
        elif fn:
            out.append((fn.group(1), ("fn",)))
        return tuple(out)
    parts = body.split(",")
    first = re.findall(r"[A-Za-z_]\w*|\*|\[", parts[0])
    names = [t for t in first if t not in "*["]
    if len(names) < 2:
        return ()
    base_words = names[:-1]
    for part in parts:
        toks = re.findall(r"[A-Za-z_]\w*|\*|\[", part)
        nm = [t for t in toks if t not in "*["]
        if nm:
            out.append((nm[-1], ("p",) if "*" in toks or "[" in toks else ("base", tuple(base_words))))
    return tuple(out)


def read_typedefs(texts):
    """{typedef name: its raw definition} from C texts (the first definition of a name wins): ('base', words) or
    ('res', class) or ('p',) or ('fn',). One scope; --all reads each unit's own (unit_typedefs)."""
    out = {}
    for text in texts:
        for _, _, body in typedef_statements(strip_c(text)):
            for name, d in typedef_entries(body):
                out.setdefault(name, d)
    return out


LINEMARK = re.compile(r'#\s*(\d+)\s+"((?:\\.|[^"\\])*)"')
C_STR = re.compile(r"\"(?:\\.|[^\"\\\n])*\"|'(?:\\.|[^'\\\n])*'")


def in_tree(f):
    return f.startswith("src/") or f.startswith("include/")


def unit_typedefs(itext):
    """The typedefs one unit sees, from its preprocessed text (gcc -E output, linemarkers kept), the tree's files only:
    ({name: def} at file scope, [(after, until, name, def)] in a block: the name means `def` for a declaration that
    stands after offset `after` (the typedef's `;`) and before offset `until` (the `}` that closes its block), both
    offsets in the unit's preprocessed text, so two declarations on one line keep their order, Positions or None (None
    when there is no block-scope typedef)). A block typedef's `def` is ('res', class), resolved where the typedef
    stands (C11 6.7.8p3): a later or inner typedef that shadows a name it uses cannot change it."""
    code, where, f, n = [], [], "", 0
    for raw in itext.split("\n"):
        if raw.startswith("#"):
            m = LINEMARK.match(raw)
            if m:
                f, n = m[2][2:] if m[2].startswith("./") else m[2], int(m[1])
            else:
                n += 1                            # a #pragma or #ident line stands for its own source line
            code.append("")
            where.append(None)
            continue
        code.append(C_STR.sub(" ", raw) if in_tree(f) else "")
        where.append((f, n))
        n += 1
    starts, pos = [], 0
    for line in code:
        starts.append(pos)
        pos += len(line) + 1
    text = "\n".join(code)
    filescope, blocks, depth, last, open_ = {}, [], 0, 0, []
    for s, e, body in typedef_statements(text):
        depth += text.count("{", last, s) - text.count("}", last, s)
        last = s
        entries = typedef_entries(body)
        if depth <= 0:
            for name, d in entries:
                filescope.setdefault(name, d)
            continue
        close, d_ = len(text), depth                # the `}` that closes the typedef's block
        for b in re.finditer(r"[{}]", text[e:]):
            d_ += 1 if b.group() == "{" else -1
            if d_ < depth:
                close = e + b.start()
                break
        # the names this typedef can see: the file scope, and the earlier block typedefs whose block is still open here
        # (in source order, so an inner one hides an outer one); its dependencies resolve there, once
        seen = [(n, b) for ps, pc, n, b in open_ if ps < s and pc >= e]
        types = Types(filescope)                  # fresh: the file scope may have grown since the last one
        types = Types(dict(seen), types) if seen else types
        for name, d in entries:                   # the declarator's own name is not in scope in its specifiers
            r = d if d[0] in ("p", "res") else ("res", ("fn", name) if d[0] == "fn" else types.words(list(d[1])))
            blocks.append((e, close, name, r))
            open_.append((e, close, name, r))
    return filescope, blocks, (Positions(text, starts, where) if blocks else None)


DECL_PREV = re.compile(r"([A-Za-z_]\w*|\S)\s*$")
NOT_A_TYPE = {"return", "else", "do", "case", "sizeof", "goto", "_Alignof", "__alignof__"}


class Positions:
    """Where an aux-info declaration stands in one unit's preprocessed text. gcc gives only (file, line) of the
    declarator's name, so the name is looked up on that line: the k-th record of (file, line, name), in parse order,
    is the k-th place on that line (or on the line's later copies, when the unit includes it again) where `name (` reads
    as a declarator (after a type word or `*`, not after an operator or `return`: a call on the same line is not it)."""

    def __init__(self, text, starts, where):
        self.text, self.starts, self.lines = text, starts, {}
        for i, w in enumerate(where):
            if w is not None:
                self.lines.setdefault(w, []).append(i)
        self.seen = {}

    def candidates(self, f, line, name):
        decl, any_ = [], []
        pat = re.compile(r"\b" + re.escape(name) + r"\s*(\)\s*)*\(")     # `void (f)(A)`: a parenthesized name too
        for i in self.lines.get((f, line), ()):
            s = self.starts[i]
            e = self.starts[i + 1] - 1 if i + 1 < len(self.starts) else len(self.text)
            for m in pat.finditer(self.text, s, e):
                any_.append(m.start())
                lead = m.start()
                if m[1]:                          # before `(f)`: the token ahead of its `(`s
                    while lead > 0 and (self.text[lead - 1].isspace() or self.text[lead - 1] == "("):
                        lead -= 1
                prev = DECL_PREV.search(self.text, max(0, lead - 200), lead)
                if prev and (prev[1] == "*" or (prev[1][0].isalpha() or prev[1][0] == "_") and prev[1] not in NOT_A_TYPE):
                    decl.append(m.start())
        return decl or any_

    def at(self, f, line, name):
        """The offset of the next record of `name` at (f, line), or None (the line is not in the text)."""
        key = (f, line, name)
        k = self.seen.get(key, 0)
        self.seen[key] = k + 1
        c = self.candidates(f, line, name)
        if c:
            return c[min(k, len(c) - 1)]
        lines = self.lines.get((f, line))
        return self.starts[lines[0]] if lines else None


class Types:
    """Type classes of the tree: `cls(type text)` -> ('i', width, sign) | ('p',) | ('f', w) | ('void',) | ('agg', tag) | ('?', name)."""

    def __init__(self, typedefs, outer=None):
        self.td = typedefs
        self.outer = outer                        # the enclosing scope's Types: a name this scope does not define
        self.memo = {}

    def name(self, n, seen=()):
        if self.outer is not None and n not in self.td:
            return self.outer.name(n, seen)
        if n in HOST_TYPES and n not in self.td:
            return HOST_TYPES[n]
        if n in self.memo:
            return self.memo[n]
        d = self.td.get(n)
        if d is None or n in seen:
            r = HOST_TYPES.get(n, ("?", n))
        elif d[0] in ("p",):
            r = ("p",)
        elif d[0] == "fn":
            r = ("fn", n)
        elif d[0] == "res":
            r = d[1]
        else:
            r = self.words(list(d[1]), seen + (n,))
        self.memo[n] = r
        return r

    def words(self, words, seen=()):
        words = [w for w in words if w not in TYPE_QUAL]
        if not words:
            return ("i", 32, "s")                 # implicit int
        if words[0] in ("struct", "union"):
            return ("agg", words[1] if len(words) > 1 else "anon")
        if words[0] == "enum":
            return ("i", 32, "s")
        if set(words) <= INT_WORDS | {"void", "float", "double"}:
            return int_class(words)
        named = [w for w in words if w not in INT_WORDS]
        return self.name(named[-1], seen) if len(named) == 1 else ("?", " ".join(words))

    def cls(self, t):
        t = re.sub(r"__attribute__\s*\(\(.*?\)\)", "", t).strip()
        if "(" in t or "*" in t or "[" in t:
            return ("p",)
        r = self.words(re.findall(r"[A-Za-z_]\w*", t))
        return ("p",) if r[0] == "fn" else r


def split_top(s):
    out, depth, cur = [], 0, ""
    for ch in s:
        depth += ch == "("
        depth -= ch == ")"
        if ch == "," and depth == 0:
            out.append(cur)
            cur = ""
        else:
            cur += ch
    return out + [cur] if cur.strip() or out else out


def parse_aux_decl(decl, definition):
    """(name, return type text, [param type texts] or None, variadic, static) of one aux-info declaration, or None."""
    m = FIRST_CALL.search(decl)
    if not m:
        return None
    i, depth = m.end() - 1, 0
    for j in range(i, len(decl)):
        depth += decl[j] == "("
        depth -= decl[j] == ")"
        if depth == 0:
            break
    else:
        return None
    inner = decl[i + 1:j].strip()
    ret = (decl[:m.start()] + decl[j + 1:]).strip()
    words = ret.split()
    static = "static" in words
    ret = " ".join(w for w in words if w not in ("extern", "static", "inline", "__inline", "__inline__"))
    if inner in ("/* ??? */", ""):
        return m.group(1), ret, None, False, static
    params = [p.strip() for p in split_top(inner)]
    variadic = params[-1:] == ["..."]
    params = params[:-1] if variadic else params
    if params == ["void"]:
        params = []
    if definition:                                # a definition's parameters carry their names: drop them
        params = [re.sub(r"\(\s*\*\s*[A-Za-z_]\w*\s*\)", "(*)", p) if "(" in p else re.sub(r"\s*\b[A-Za-z_]\w*\s*((?:\[[^\]]*\]\s*)*)$", r" \1", p).strip()
                  for p in params]
    return m.group(1), ret, params, variadic, static


def promote(types, t):
    """The default argument promotion of a parameter type: a narrow integer passes as int, float as double."""
    c = types.cls(t)
    if c[0] == "i" and c[1] in (8, 16):
        return "int"
    return "double" if c == ("f", 32) else t


def resolve(types, sig):
    """A signature (ret, params|None, variadic) with its type texts reduced to classes in `types`' scope."""
    ret, params, variadic = sig
    return types.cls(ret), None if params is None else tuple(types.cls(p) for p in params), variadic


def diff_classes(types, decl, ref):
    """The mismatch classes between a declaration and the real signature, both (ret, params|None, variadic), in one scope."""
    return diff_resolved(resolve(types, decl), resolve(types, ref))


def diff_resolved(decl, ref):
    """The mismatch classes between two resolved signatures (`resolve`), each resolved in its own unit's scope."""
    out = set()

    def one(ca, cb, where):
        if ca == cb:
            return
        ka, kb = ca[0], cb[0]
        if "void" in (ka, kb):
            out.add("RET" if where == "ret" else "COUNT")
        elif {ka, kb} == {"p", "i"}:
            out.add("PTRINT")
        elif ka == kb == "i":
            out.add("WIDTH" if ca[1] != cb[1] else "SIGN")
        elif "f" in (ka, kb):
            out.add("FLOAT")
        elif "agg" in (ka, kb):
            out.add("AGG")
        else:
            out.add("TYPE")

    one(decl[0], ref[0], "ret")
    if decl[1] is not None and ref[1] is not None:
        if len(decl[1]) != len(ref[1]) or decl[2] != ref[2]:
            out.add("COUNT")
        for a, b in zip(decl[1], ref[1]):
            one(a, b, "param")
    return out


def show_sig(name, sig):
    ret, params, variadic = sig
    p = "" if params is None else ", ".join(params + (["..."] if variadic else [])) or "void"
    return f"{ret} {name}({p})"


def settings_flags(root, pc_check):
    """`flags(rel)`: pc_check.gcc_flags(root, rel) (pc-check's flags for a game unit), from pc_check's memo (one call per
    compiler and per-file override); a unit with no settings gets `-Iinclude -DVERSION_PC`."""
    memo = pc_check.gcc_flags_memo(root)

    def flags(rel):
        try:
            return memo(root, rel)
        except Exception:
            return ["-Iinclude", "-DVERSION_PC"]
    return flags


def all_units(root, pc):
    """([(rel, scope, gcc argv)], [setup errors]) of every unit: game units with pc-check's flags, src/pc/ ones with the
    PC build's own command. With `pc`, a missing build/pc/build.ninja, a failed `ninja -t commands` or one that lists no
    src/pc/ unit is an error: the check cannot cover what it was asked to (--no-pc leaves src/pc/ out on purpose)."""
    sys.path.insert(0, str(root / "tools" / "pc"))
    sys.path.insert(0, str(root / "tools"))
    sys.path.insert(0, str(root))
    base = ["gcc", "-m64", "-std=gnu17", "-fsyntax-only", "-funsigned-char", "-DVERSION_PC", "-DNON_MATCHING", "-DM2CTX"]
    try:
        import pc_check
        flags = settings_flags(root, pc_check)
    except Exception:
        def flags(rel):
            return ["-Iinclude", "-DVERSION_PC"]
    units = []
    for p in sorted((root / "src").rglob("*.c")):
        rel = p.relative_to(root).as_posix()
        parts = rel.split("/")
        if parts[1] in ("main", "logo"):
            units.append((rel, parts[1], base + flags(rel) + [rel]))
        elif parts[1] == "ovl" and len(parts) > 3:
            units.append((rel, "ovl:" + parts[2], base + flags(rel) + [rel]))
    errors = []
    if pc:
        ninja = root / "build" / "pc" / "build.ninja"
        if not ninja.exists():
            errors.append("no build/pc/build.ninja: src/pc/ cannot be checked (run `make pc` once; --no-pc leaves src/pc/ out)")
            return units, errors
        import shlex
        try:
            r = subprocess.run(["ninja", "-f", str(ninja), "-t", "commands"], cwd=root, capture_output=True, text=True)
        except OSError as e:
            errors.append(f"ninja -t commands: {e} (--no-pc leaves src/pc/ out)")
            return units, errors
        if r.returncode:
            first = (r.stderr.strip().splitlines() or r.stdout.strip().splitlines() or ["no output"])[0]
            errors.append(f"`ninja -f build/pc/build.ninja -t commands` failed (exit {r.returncode}): {first}")
            return units, errors
        seen = set()
        for line in r.stdout.splitlines():
            if not line.startswith("gcc ") or " -c src/pc/" not in line:
                continue
            argv = shlex.split(line)
            rel = argv[argv.index("-c") + 1]
            if rel in seen or not rel.endswith(".c") or not (root / rel).exists():
                continue
            seen.add(rel)
            keep, skip = [], False
            for a in argv[1:]:
                if skip:
                    skip = False
                elif a in ("-o", "-MF"):
                    skip = True
                elif a not in ("-c", "-MMD", "-MD", "-g") and not a.startswith("-O") and not a.startswith("-W"):
                    keep.append(a)
            units.append((rel, "pc", ["gcc", "-fsyntax-only", *keep]))
        if not seen:
            errors.append("build/pc/build.ninja lists no src/pc/ compile command: src/pc/ cannot be checked (--no-pc leaves it out)")
    return units, errors


def aux_records(root, unit, tmp):
    """([(file, line, kind, decl text)], unit_typedefs(...)) of one unit (aux-info, its files limited to src/ and include/,
    and the typedefs of its preprocessed text), or (None, the first error line)."""
    rel, scope, argv = unit
    stem = rel.replace("/", "__")
    out, dump = Path(tmp) / (stem + ".aux"), Path(tmp) / (stem + "-")
    r = subprocess.run(["nice", *argv, "-aux-info", str(out), "-save-temps", "-dumpdir", str(dump)],
                       cwd=root, capture_output=True, text=True)
    pre = Path(str(dump) + Path(rel).stem + ".i")
    if r.returncode or not out.exists() or not pre.exists():
        return None, (r.stderr.strip().splitlines() or ["no output"])[0]
    recs = []
    for line in out.read_text(errors="replace").splitlines():
        m = AUX.match(line)
        if not m or m["style"] == "I":
            continue
        f = m["file"]
        if f.startswith("./"):
            f = f[2:]
        if not in_tree(f):
            continue
        recs.append((f, int(m["line"]), m["kind"] if m["style"] == "N" or m["kind"] == "C" else "K", m["decl"]))   # K: an old-style definition
    td = unit_typedefs(pre.read_text(errors="replace"))
    pre.unlink()
    return (recs, td), None


def load_allow(path):
    """[(file, name, CLASSES, reason)] of an --allow file: `<file> <name> <CLASSES>  # reason` per line (the reason is
    required); blank lines and lines starting with `#` are comments. Raises ValueError on a bad line."""
    out = []
    for i, line in enumerate(Path(path).read_text().splitlines(), 1):
        s = line.strip()
        if not s or s.startswith("#"):
            continue
        site, _, reason = s.partition("#")
        fields = site.split()
        if len(fields) != 3 or not reason.strip():
            raise ValueError(f"{path}:{i}: expected `<file> <name> <CLASSES>  # reason`, got {s!r}")
        out.append((*fields, reason.strip()))
    return out


def main_all(root, jobs, pc=True, show=True, allow=None):
    import tempfile
    from concurrent.futures import ThreadPoolExecutor
    from collections import Counter, defaultdict
    root = Path(root).resolve()
    try:
        allowed = load_allow(allow) if allow else []
    except (OSError, ValueError) as e:
        print(f"xdeclcheck --all: error: {e}", file=sys.stderr)
        return 2
    units, errors = all_units(root, pc)
    for e in errors:
        print(f"xdeclcheck --all: error: {e}", file=sys.stderr)
    if errors:
        return 2
    if not units:
        print("xdeclcheck --all: no units under src/", file=sys.stderr)
        return 2
    owned, main_names = defaultdict(set), set()
    for p in sorted((root / "src").rglob("*.c")):
        parts = p.relative_to(root).parts
        names = set(INCLUDE_ASM.findall(p.read_text(errors="replace")))
        if parts[1] == "ovl" and len(parts) > 3:
            owned[parts[2]] |= names
        elif parts[1] == "main":
            main_names |= names
    with tempfile.TemporaryDirectory() as tmp, ThreadPoolExecutor(max_workers=max(1, min(16, jobs))) as pool:
        results = list(pool.map(lambda u: aux_records(root, u, tmp), units))
    failed = [(u[0], err) for u, (res, err) in zip(units, results) if res is None]
    for rel, err in failed:
        print(f"xdeclcheck --all: {rel}: the compile failed: {err}", file=sys.stderr)
    if failed:
        return 2
    raw = []                                      # (unit scope, file, line, kind, name, sig, resolved sig, ovl hint)
    for (rel, scope, _), ((recs, (filescope, blocks, loc)), _) in zip(units, results):
        unit_types, scoped = Types(filescope), {}

        def types_at(f, line, name):
            """The unit's Types where the declaration of `name` at (f, line) stands: its file scope, plus the block-scope
            typedefs whose block holds that position (Positions: the position on the line, not the line)."""
            if not blocks:
                return unit_types
            at = loc.at(f, line, name)
            inner = tuple(i for i, b in enumerate(blocks) if at is not None and b[0] < at < b[1])
            if not inner:
                return unit_types
            if inner not in scoped:
                # block typedefs come resolved where they stand ('res'); a file-scope one resolves in the file scope
                scoped[inner] = Types({blocks[i][2]: blocks[i][3] for i in inner}, unit_types)
            return scoped[inner]
        for f, line, kind, decl in recs:
            parsed = parse_aux_decl(decl, kind in ("F", "K"))
            if not parsed:
                continue
            name, ret, params, variadic, static = parsed
            types = types_at(f, line, name)
            if kind == "K":                       # an old-style definition: callers pass the promoted types (C11 6.5.2.2p6)
                kind = "F"
                params = [promote(types, t) for t in params] if params is not None else None
            if static:
                continue                          # internal linkage: the unit's own, the compiler sees every use
            hint = None
            if scope == "pc":
                m = PC_NAME.match(name)
                if m:
                    name, hint = m["name"], m["ovl"]
            if name == "main":
                continue                          # every program under src/pc/ has its own
            if scope in ("main", "ovl") or scope.startswith("ovl:"):     # the game's units say which names are main's
                if kind == "F":
                    (owned[scope[4:]] if scope.startswith("ovl:") else main_names).add(name)
                elif f.startswith("include/") and not f.startswith("include/ovl/"):
                    main_names.add(name)
            sig = (ret, params, variadic)
            raw.append((scope, f, line, kind, name, sig, resolve(types, sig), hint))
    groups = defaultdict(dict)
    for scope, f, line, kind, name, sig, rsig, hint in raw:
        if scope == "logo":
            ns = "logo"
        elif hint:
            ns = "ovl:" + hint
        elif scope.startswith("ovl:"):
            o = scope[4:]
            ns = scope if name in owned[o] or name not in main_names else "main"
        elif scope == "pc":
            if name in main_names:
                ns = "main"
            elif f.startswith("include/ovl/") or OVL_ADDR.match(name):
                continue                          # an overlay's function under its plain name: which overlay is the test's business
            else:
                ns = "pc"                         # the port's own functions
        else:
            ns = "main"
        # one site per resolution: a header line its units read through different typedefs is judged in each meaning
        groups[(ns, name)].setdefault((f, line, kind, repr(rsig)), (sig, rsig))
    findings, ndecl = [], 0
    for (ns, name), recs in sorted(groups.items()):
        ndecl += len({k[:3] for k in recs})
        defs = sorted(k for k in recs if k[2] == "F")
        heads = sorted(k for k in recs if k[2] == "C" and k[0].startswith("include/"))
        if defs:
            ref, label = defs[0], "definition"
        else:
            pool_ = heads or sorted(recs)
            proto = [k for k in pool_ if recs[k][1][1] is not None] or pool_
            counts = Counter(k[3] for k in proto)
            ref = max(proto, key=lambda k: (counts[k[3]], [-ord(c) for c in k[0]], -k[1]))
            label = "header" if heads else "majority declaration" if counts[ref[3]] > 1 else "other declaration"
        for k in sorted(recs):
            if k == ref:
                continue
            cl = diff_resolved(recs[k][1], recs[ref][1])
            if cl:
                findings.append((k, ns, name, cl, recs[k][0], ref, label, recs[ref][0]))
    out, ok, used = [], [], set()
    for k, ns, name, cl, sig, ref, label, rsig in sorted(findings, key=lambda x: (x[0], x[2])):
        tag = "crash" if cl & CRASH else "value" if cl & VALUE else "type"
        classes = ",".join(sorted(cl))
        line = (f"{k[0]}:{k[1]}: XDECL-ALL {tag} [{classes}] {name} ({ns}): `{show_sig(name, sig)}` here, "
                f"`{show_sig(name, rsig)}` at {ref[0]}:{ref[1]} ({label})")
        hit = [i for i, a in enumerate(allowed) if a[:3] == (k[0], name, classes)]
        if hit:
            used.add(hit[0])
            ok.append(line.replace(" XDECL-ALL ", " XDECL-ALLOWED ", 1) + f" -- allowed: {allowed[hit[0]][3]}")
        else:
            out.append(line)
    out, ok = list(dict.fromkeys(out)), list(dict.fromkeys(ok))   # a macro that declares a wrapper and its real twin on one line: one site
    if show:
        for l in ok + out:
            print(l)
    for i, a in enumerate(allowed):
        if i not in used:
            print(f"xdeclcheck --all: note: allow entry `{a[0]} {a[1]} {a[2]}` matches no site: remove it from {allow}")
    by = Counter(l.split()[2] for l in out)
    print(f"xdeclcheck --all: {len(units)} units, {ndecl} declaration sites, {len(out)} mismatch(es)"
          f" (crash {by['crash']}, value {by['value']}, type {by['type']})" + (f", {len(ok)} allowed" if allowed else ""))
    return 1 if out else 0


def main():
    args = sys.argv[1:]
    if args[:1] in (["--base"], ["--head"]):
        import argparse
        ap = argparse.ArgumentParser(prog="xdeclcheck.py --base")
        ap.add_argument("--base", required=True, metavar="REV", help="baseline declaration shapes, accounting for the range's renames")
        ap.add_argument("--head", default="HEAD", metavar="REV", help="range tip (default HEAD)")
        o = ap.parse_args(args)
        return main_range(o.base, o.head, baseline=True)
    if args[:1] == ["--all"]:
        import argparse, os
        ap = argparse.ArgumentParser(prog="xdeclcheck.py --all")
        ap.add_argument("--all", action="store_true")
        ap.add_argument("--root", default=str(Path(__file__).resolve().parent.parent))
        ap.add_argument("-j", "--jobs", type=int, default=min(16, os.cpu_count() or 1), help="parallel gcc runs (at most 16)")
        ap.add_argument("--no-pc", action="store_true", help="leave src/pc/ out (no PC build needed); without it a missing PC build is an error")
        ap.add_argument("--summary", action="store_true", help="the summary line only (errors and allow notes still print)")
        ap.add_argument("--allow", metavar="FILE", help="known sites, `<file> <name> <CLASSES>  # reason` per line (config/xdecl_allow.txt)")
        o = ap.parse_args(args)
        return main_all(o.root, o.jobs, pc=not o.no_pc, show=not o.summary, allow=o.allow)
    if args[:1] == ["--range"]:
        if len(args) != 3:
            print("usage: xdeclcheck.py --range A B", file=sys.stderr)
            return 2
        return main_range(args[1], args[2])
    if len(args) not in (3, 4) or args[0].startswith("--"):
        print("usage: xdeclcheck.py --range A B | xdeclcheck.py ORIG NEW OTHERDIR [TARGET]", file=sys.stderr)
        return 2
    orig, new, other = Path(args[0]).read_text(errors="replace"), Path(args[1]).read_text(errors="replace"), Path(args[2])
    cfg = Path(__file__).resolve().parent.parent / CONFIG
    here = args[3] if len(args) == 4 else repo_ident(args[1])          # TARGET: the repo path a scratch NEW stands for; none known: nothing is excused
    lines = conflicts(orig, new, [(repo_ident(p) or p.name, p.read_text(errors="replace")) for p in sorted(other.glob("*.c"))],
                      here=here, exceptions=load_exceptions(cfg.read_text() if cfg.exists() else ""))
    for l in lines:
        print(l)
    return 1 if any(not l.startswith("XDECL-OK") for l in lines) else 0


if __name__ == "__main__":
    sys.exit(main())
