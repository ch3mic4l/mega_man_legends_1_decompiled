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

Output: one line per finding `keepname: PATH: FUNC: <what> (commit SUBJECT)`, then `keepname: N finding(s)`. Exit 0 none, 1 findings,
2 usage or git error. Tests: tests/test_keepname.py.
"""
import argparse
import os
import re
import subprocess
import sys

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


def in_scope(path):
    return path.startswith(SCOPES) and path.endswith((".c", ".h"))


def show(rev, path):
    """PATH's text at REV (`:` = the index), or None when it is not there."""
    return git("show", f"{rev}:{path}" if rev != ":" else f":{path}", check=False)


def check_change(old_rev, new_rev, paths, subject):
    out = []
    for p in paths:
        if not in_scope(p):
            continue
        a, b = show(old_rev, p), show(new_rev, p)
        if a is None or b is None:
            continue
        out += [f"keepname: {p}: {fn}: {msg} (commit `{subject[:80]}`)" for fn, msg in renames(a, b)]
    return out


def staged(msg_file):
    subject = ""
    if msg_file:
        try:
            with open(msg_file, errors="replace") as f:
                subject = next((ln.strip() for ln in f if ln.strip() and not ln.startswith("#")), "")
        except OSError as e:
            raise RuntimeError(f"cannot read {msg_file}: {e}")
    if SYM_RE.match(subject):
        return []
    gitdir = git("rev-parse", "--git-dir").strip()
    if os.path.exists(os.path.join(gitdir, "MERGE_HEAD")) or git("rev-parse", "--verify", "--quiet", "HEAD", check=False) is None:
        return []
    paths = git("diff", "--cached", "--name-only", "--diff-filter=M").split()
    return check_change("HEAD", ":", paths, subject or "(staged)")


def ranged(rng):
    if ".." not in rng:
        raise RuntimeError(f"--range needs BASE..TIP, got {rng!r}")
    out = []
    for ln in git("log", "--first-parent", "--no-merges", "--format=%H %s", rng).splitlines():
        sha, _, subject = ln.partition(" ")
        if SYM_RE.match(subject):
            continue
        paths = git("diff-tree", "--no-commit-id", "-r", "--name-only", "--diff-filter=M", f"{sha}^", sha).split()
        out += [f"{x} at {sha[:10]}" for x in check_change(f"{sha}^", sha, paths, subject)]
    return out


def main(argv=None):
    ap = argparse.ArgumentParser(prog="keepname.py", description="Flag an existing local or parameter renamed outside a [sym] commit.")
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
        print("keepname: keep the existing name (put a rename in its own `[sym]` commit: CLAUDE.md \"Commits\"; retro 2026-12-14 #3)",
              file=sys.stderr)
    return 1 if found else 0


if __name__ == "__main__":
    sys.exit(main())
