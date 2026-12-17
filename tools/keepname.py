#!/usr/bin/env python3
"""tools/keepname.py: the keep-name check (m7-retrotool32, retro 2026-12-14 #3 / 2026-12-13 #3; evidence `m7-subrec231-r1-review.md:3`,
`m7-promo1hits1-r1-review.md:5`): an existing local variable or parameter of a C function renamed in a commit that is not a `[sym]`
commit. Renames go in their own `[sym]` commit (CLAUDE.md "Commits", the naming pass); a promotion, a typing or subrec commit keeps the
names it found.

    python3 tools/keepname.py --staged [--msg FILE]      # the commit-msg hook (.githooks/commit-msg): HEAD against the index
    .venv/bin/python tools/keepname.py --range BASE..TIP  # each first-parent non-merge commit of the range against its parent

Read: the `.c`/`.h` files under `src/` and `include/` the commit changes. A function is a top-level C definition `NAME(PARAMS) {` (a body
under `#ifdef NON_MATCHING` counts; `INCLUDE_ASM` is no body); one that is C both before and after is compared:
- a parameter at the same position with another name, the old name gone from the parameter list (a reorder is none);
- a local declaration gone (its name appears nowhere in the new body) while another was added: paired in order when as many were added
  as removed, else by their position in the function's declaration list. "Renamed (or replaced)": a rewrite that drops one temporary
  and adds another reads the same; that is the override's case.
Skipped: a commit whose subject starts with `[sym]`, a merge (the hook: `MERGE_HEAD` present), a function new or gone in the commit.
`MML_KEEPNAME_SKIP=<reason>` (the orchestrator's alone, like `MML_COMMITORDER_SKIP`; coders never set it) prints the reason and passes.

Signedness (the second half of retro 2026-12-14 #3, m7-retrotool32fix1; evidence `m7-subrec233-r1-review.md:5`, an s32 store replaced by
a u32 field): in a changed `src/` `.c` file (not `src/pc/`), a typed access on an added line of a function that replaces a raw view on a
removed line of the same function, at the same offset and width, whose (effective) signedness differs from the view's, is a finding, for
loads and stores alike (`*(s32 *)((u8 *)rec + 0xC8) = 0;` -> `hit->f4.w = 0;` with `f4.w` u32). The text half of subreclint's
`cast-sign` (`subreclint.replaced_view_sign`, layouts from extentlint's TypeDB over the PS1 branch of the revision's `include/` headers
and the file): no object is read, so a view whose own signedness is undecidable (plain `char`) is left to subreclint. Checked in every
commit, `[sym]` ones too (a field name is no rename; merges are skipped). A file the layouts cannot be read for prints
`keepname: PATH: unparsed (...)` as a finding, never a pass (docs/lane-rules.md [C33]).

Output: one line per finding `keepname: PATH: FUNC: <what> (commit SUBJECT)` (a sign finding: `FUNC: sign: ...`), then `keepname: N finding(s)`. Exit 0 none, 1 findings,
2 usage or git error. Tests: tests/test_keepname.py.
"""
import argparse
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

SCOPES = ("src/", "include/")
SYM_RE = re.compile(r"^\s*\[sym\]")
KEYWORDS = frozenset("""return goto case default else if while for do switch break continue sizeof typedef""".split())
QUALIFIERS = r"(?:const|volatile|static|register|unsigned|signed|extern|inline)"
DECL_RE = re.compile(rf"^(?:{QUALIFIERS}\s+)*(?:(?:struct|union|enum)\s+\w+|(?P<type>\w+))(?:\s+(?:const|volatile|int|long|short|char))*"
                     r"(?P<rest>(?:\s*\*+\s*|\s+)\(?\s*\**\s*\w+.*)$", re.S)
DECLARATOR_RE = re.compile(r"^\s*\(?\s*\**\s*(?:const\s+|volatile\s+)*(\w+)\s*\)?\s*(?:\[[^\]]*\]\s*)*(?:\([^)]*\)\s*)?(?:=.*)?$", re.S)
DEF_RE = re.compile(r"(\w+)\s*\(([^;{}()]*(?:\([^;{}()]*\)[^;{}()]*)*)\)\s*$")


def git(*args, check=True):
    p = subprocess.run(["git", *args], capture_output=True, text=True)
    if check and p.returncode != 0:
        raise RuntimeError(f"git {' '.join(args)}: {p.stderr.strip()[:200]}")
    return p.stdout if p.returncode == 0 else None


def strip_c(text):
    """TEXT without comments, string and char literals and preprocessor lines (each replaced by blanks, newlines kept)."""
    out, i, n = [], 0, len(text)
    while i < n:
        c = text[i]
        if text.startswith("/*", i):
            j = text.find("*/", i + 2)
            j = n if j < 0 else j + 2
            out.append(re.sub(r"[^\n]", " ", text[i:j]))
            i = j
        elif text.startswith("//", i):
            j = text.find("\n", i)
            j = n if j < 0 else j
            out.append(" " * (j - i))
            i = j
        elif c in "\"'":
            j = i + 1
            while j < n and text[j] != c and text[j] != "\n":
                j += 2 if text[j] == "\\" else 1
            j = min(j, n)
            if j < n and text[j] == c:
                j += 1
            out.append(re.sub(r"[^\n]", " ", text[i:j]))
            i = j
        else:
            out.append(c)
            i += 1
    lines, cont = [], False
    for ln in "".join(out).split("\n"):
        if cont or ln.lstrip().startswith("#"):
            cont = ln.rstrip().endswith("\\")
            lines.append("")
        else:
            lines.append(ln)
    return "\n".join(lines)


def split_top(text, sep=","):
    parts, depth, cur = [], 0, []
    for c in text:
        if c in "([{":
            depth += 1
        elif c in ")]}":
            depth -= 1
        if c == sep and depth == 0:
            parts.append("".join(cur))
            cur = []
        else:
            cur.append(c)
    parts.append("".join(cur))
    return parts


def param_names(params):
    out = []
    for p in split_top(params):
        p = p.strip()
        if not p or p in ("void", "..."):
            continue
        m = re.search(r"\(\s*\*+\s*(\w+)\s*\)", p) or re.search(r"(\w+)\s*(?:\[[^\]]*\]\s*)*$", p)
        if m and m.group(1) not in ("void",):
            out.append(m.group(1))
    return out


def local_names(body):
    """The names BODY declares, in order (each statement at any depth that reads as `TYPE declarator[, declarator...]`)."""
    out = []
    for st in re.split(r"[;{}]", body):
        st = " ".join(st.split())
        m = DECL_RE.match(st)
        if not m or (m.group("type") or "") in KEYWORDS or re.search(r"[:?]", st.split("=")[0]):
            continue
        decls = split_top(m.group("rest"))
        names = [d.group(1) for d in (DECLARATOR_RE.match(x) for x in decls) if d]
        if len(names) == len(decls):
            out += [x for x in names if x not in KEYWORDS]
    return out


def functions(text):
    """{name: (parameter names, local names, body)} of TEXT's top-level C definitions (a second definition of a name: `name#2`)."""
    s = strip_c(text)
    out, depth, i, start = {}, 0, 0, 0
    while i < len(s):
        c = s[i]
        if c == "{":
            if depth == 0:
                m = DEF_RE.search(s[start:i])
                j, d = i + 1, 1
                while j < len(s) and d:
                    d += {"{": 1, "}": -1}.get(s[j], 0)
                    j += 1
                if m and m.group(1) not in KEYWORDS and not re.search(r"=\s*$", s[start:start + m.start()]):
                    name, k = m.group(1), 2
                    while name in out:
                        name, k = f"{m.group(1)}#{k}", k + 1
                    body = s[i + 1:j - 1]
                    out[name] = (param_names(m.group(2)), local_names(body), body)
                i, start = j, j
                continue
            depth += 1
        elif c == "}":
            depth -= 1
        elif c == ";" and depth == 0:
            start = i + 1
        i += 1
    return out


def renames(old_text, new_text):
    """[(function, message)] for the names OLD_TEXT's functions had that NEW_TEXT's same functions renamed."""
    old, new = functions(old_text), functions(new_text)
    out = []
    for name in old:
        if name not in new:
            continue
        (op, ol, _ob), (np_, nl, nb) = old[name], new[name]
        if len(op) == len(np_):
            for a, b in zip(op, np_):
                if a != b and a not in np_:
                    out.append((name, f"parameter `{a}` renamed to `{b}`"))
        present = lambda x: re.search(rf"(?<!\w){re.escape(x)}(?!\w)", nb)
        gone = [x for x in dict.fromkeys(ol) if x not in nl and x not in np_ and not present(x)]
        added = [x for x in dict.fromkeys(nl) if x not in ol and x not in op]
        if not gone or not added:
            continue
        if len(gone) == len(added):
            pairs = list(zip(gone, added))
        else:
            pairs = [(a, nl[ol.index(a)]) for a in gone if ol.index(a) < len(nl) and nl[ol.index(a)] in added]
        out += [(name, f"local `{a}` renamed (or replaced) to `{b}`") for a, b in pairs]
    return out


RAW_CAST_RE = re.compile(r"\(\s*(?:const\s+|volatile\s+)*(?:[us](?:8|16|32)|u?int(?:8|16|32)|sint(?:8|16|32)|char|short|int|long)\s*\*\s*\)")


def sign_in_scope(path):
    return path.startswith("src/") and not path.startswith("src/pc/") and path.endswith(".c")


def offset_cast_accesses(sr, f, line_no, line):
    """The typed accesses of one stripped LINE of function F through an inline offset cast, `((T *)((u8 *)x + N))->a.b` (subrec233's
    `((StgHitC4 *)((u8 *)effect + 0xC4))->f4.w`), which subreclint's TYPED form (`((T *)x)->a`) does not read: offset N + the member's."""
    out = []
    pat = re.compile(r"\(\s*\(\s*(\w+)\s*\*\s*\)\s*\(\s*\(\s*[us]8\s*\*\s*\)\s*([A-Za-z_]\w*)\s*\+\s*(" + sr.NUM + r")\s*\)\s*\)"
                     + sr.CHAIN)
    for m in pat.finditer(line):
        before = line[:m.start()].rstrip()
        if before.endswith("&") and not before.endswith("&&"):
            continue                                         # an address, not an access
        r = f.chain(m.group(1), m.group(4), True)
        if isinstance(r, str):
            continue
        ty, cnt, off, size, member, path, owner = r
        if cnt or ty not in sr.SCALAR:
            continue
        w, sg = sr.SCALAR[ty]
        cm = re.search(r"\(\s*(\w+)\s*\)\s*$", before)
        after = line[m.end():]
        store = re.match(r"\s*=(?!=)", after) is not None
        base_off = sr.num(m.group(3))
        out.append(sr.Access(key=f"{m.group(2)}:{base_off + off:#x}:{w}:{sg}", path=f"(({m.group(1)} *)({m.group(2)} + {m.group(3)})){m.group(4).strip()}",
                             base=m.group(2), tname=m.group(1), member=member, off=base_off + off, width=w, signed=sg, aggregate=False,
                             size=size, cast=cm.group(1) if cm and cm.group(1) in sr.SCALAR else None, line=line_no, raw=False,
                             owner=owner, store=store))
    return out


def sign_changes(old_text, new_text, old_headers, new_headers):
    """[(function, message)] for the typed accesses NEW_TEXT's functions added over a removed raw view of OLD_TEXT's same function at the
    same offset and width with the other signedness (loads and stores; `subreclint.replaced_view_sign`). OLD_/NEW_HEADERS: the header
    texts (`include/*.h`) of each revision."""
    import subreclint
    import tablecheck

    def spans(text):                                         # what subreclint.functions reads, without building a Func per function
        lines = text.split("\n")
        found = list(tablecheck._function_spans(lines))
        rest = list(lines)
        for _, i, k in found:
            rest[i:k + 1] = [""] * (k + 1 - i)
        texts = {}
        for name, i, k in found:
            texts.setdefault(name, ("\n".join(lines[i:k + 1]) + "\n", i + 1))
        return texts, "\n".join(rest)

    old_spans, old_globals = spans(old_text)
    new_spans, new_globals = spans(new_text)
    # m7-orchtools1: only a function whose text changed is parsed (a Func per function of both revisions was most of the scan's cost
    # on a many-file commit), and the new revision's layouts only once a changed function removed a raw view.
    changed = [n for n, (text, _) in new_spans.items() if n in old_spans and old_spans[n][0] != text
               and subreclint.strip(old_spans[n][0]) != subreclint.strip(text)]
    if not changed:
        return []
    old_db = subreclint.typedb(list(old_headers.values()), old_text)
    old_types = subreclint.global_types("\n".join(old_headers.values()))
    new_db = new_types = None
    out = []
    for name in changed:
        b = subreclint.Func(name, old_spans[name][0], old_spans[name][1], old_db, old_globals)
        b.types = {**old_types, **b.types}
        new_fn_text, new_first = new_spans[name]
        rem, add = subreclint.removed_added(subreclint.strip(b.text), subreclint.strip(new_fn_text))
        base_raw = [x for i, ln in enumerate(b.lines) if i in rem for x in b.accesses(i, ln) if x.raw]
        if not base_raw:
            continue
        if new_db is None:
            new_db = subreclint.typedb(list(new_headers.values()), new_text)
            new_types = subreclint.global_types("\n".join(new_headers.values()))
        f = subreclint.Func(name, new_fn_text, new_first, new_db, new_globals)
        f.types = {**new_types, **f.types}
        extra = [x for i, ln in enumerate(f.lines) for x in offset_cast_accesses(subreclint, f, f.first + i, ln)]
        for x in f.all_accesses() + extra:
            if x.raw or x.why or x.aggregate or x.signed is None or (x.line - f.first) not in add:
                continue
            r = subreclint.replaced_view_sign(x, base_raw, lambda: True)   # the undecidable-`char` waiver needs the object: subreclint's
            if r:
                kind = "store" if x.store else "load"
                out.append((name, f"sign: the {kind} `{x.path}` (line {x.line}) {r[1]}"))
    return out


def in_scope(path):
    return path.startswith(SCOPES) and path.endswith((".c", ".h"))


def show(rev, path):
    """PATH's text at REV (`:` = the index), or None when it is not there."""
    return git("show", f"{rev}:{path}" if rev != ":" else f":{path}", check=False)


def headers_at(rev):
    """{path: text} of the `include/` headers at REV (`:` = the index)."""
    names = (git("ls-files", "--", "include") if rev == ":" else git("ls-tree", "-r", "--name-only", rev, "--", "include")).split()
    return {p: show(rev, p) or "" for p in names if p.endswith(".h")}


def check_change(old_rev, new_rev, paths, subject, names=True):
    """Findings of one change: renames (NAMES false: a `[sym]` commit, renames allowed) and signedness changes."""
    out, headers = [], {}
    for p in paths:
        if not in_scope(p):
            continue
        a, b = show(old_rev, p), show(new_rev, p)
        if a is None or b is None:
            continue
        if names:
            out += [f"keepname: {p}: {fn}: {msg} (commit `{subject[:80]}`)" for fn, msg in renames(a, b)]
        if not sign_in_scope(p):
            continue
        kept = set(strip_c(b).split("\n"))                 # built once (m7-orchtools1: it was rebuilt, and B stripped, per line of A)
        rem = [ln for ln in strip_c(a).split("\n") if ln not in kept]
        if not any(RAW_CAST_RE.search(ln) or re.search(r"\w\s*\[", ln) for ln in rem):
            continue                                         # no removed line could hold a raw view: nothing to compare
        try:
            for rev in (old_rev, new_rev):
                if rev not in headers:
                    headers[rev] = headers_at(rev)
            found = sign_changes(a, b, headers[old_rev], headers[new_rev])
        except Exception as e:                               # [C33]: text the check cannot read is no pass
            out.append(f"keepname: {p}: unparsed ({type(e).__name__}: {str(e)[:120]}) (commit `{subject[:80]}`)")
            continue
        out += [f"keepname: {p}: {fn}: {msg} (commit `{subject[:80]}`)" for fn, msg in found]
    return out


def staged(msg_file):
    subject = ""
    if msg_file:
        try:
            with open(msg_file, errors="replace") as f:
                subject = next((ln.strip() for ln in f if ln.strip() and not ln.startswith("#")), "")
        except OSError as e:
            raise RuntimeError(f"cannot read {msg_file}: {e}")
    gitdir = git("rev-parse", "--git-dir").strip()
    if os.path.exists(os.path.join(gitdir, "MERGE_HEAD")) or git("rev-parse", "--verify", "--quiet", "HEAD", check=False) is None:
        return []
    paths = git("diff", "--cached", "--name-only", "--diff-filter=M").split()
    return check_change("HEAD", ":", paths, subject or "(staged)", names=not SYM_RE.match(subject))


def ranged(rng):
    if ".." not in rng:
        raise RuntimeError(f"--range needs BASE..TIP, got {rng!r}")
    out = []
    for ln in git("log", "--first-parent", "--no-merges", "--format=%H %s", rng).splitlines():
        sha, _, subject = ln.partition(" ")
        paths = git("diff-tree", "--no-commit-id", "-r", "--name-only", "--diff-filter=M", f"{sha}^", sha).split()
        out += [f"{x} at {sha[:10]}" for x in check_change(f"{sha}^", sha, paths, subject, names=not SYM_RE.match(subject))]
    return out


def main(argv=None):
    ap = argparse.ArgumentParser(prog="keepname.py", description="Flag an existing local or parameter renamed outside a [sym] commit, "
                                 "and a raw view replaced by a field of the other signedness.")
    g = ap.add_mutually_exclusive_group(required=True)
    g.add_argument("--staged", action="store_true", help="HEAD against the index (the commit-msg hook)")
    g.add_argument("--range", metavar="BASE..TIP", help="each first-parent non-merge commit of the range")
    ap.add_argument("--msg", metavar="FILE", help="the commit message file (the hook's $1): a [sym] subject passes")
    try:
        a = ap.parse_args(argv)
    except SystemExit as e:
        return 2 if e.code else 0
    skip = os.environ.get("MML_KEEPNAME_SKIP", "").strip()
    try:
        found = staged(a.msg) if a.staged else ranged(a.range)
    except RuntimeError as e:
        print(f"keepname: error: {e}", file=sys.stderr)
        return 2
    for x in found:
        print(x)
    print(f"keepname: {len(found)} finding(s)")
    if found and skip:
        print(f"keepname: MML_KEEPNAME_SKIP set ({skip}): passed")
        return 0
    if found and a.staged:
        print("keepname: keep the existing name (put a rename in its own `[sym]` commit: CLAUDE.md \"Commits\"), and keep a raw view "
              "whose field has the other signedness raw and /* PS1-layout */-tagged (retro 2026-12-14 #3)", file=sys.stderr)
    return 1 if found else 0


if __name__ == "__main__":
    sys.exit(main())
