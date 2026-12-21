#!/usr/bin/env python3
"""cleangate.py (m7-wave25-prep r2): the cleanliness gate for a function that came from a permuter hint.  Static: reads text only, compiles nothing.
Installed next to swarm.sh (wave25/install25.sh); `swarm.sh finish` / `swarm.sh gate` call it for every function that has a hint file, the farm's
hit hints (mode `hit`) and the improved near-miss hints (mode `near`), and `swarm.sh check` calls it to decide whether a try is a *clean* candidate.

  cleangate.py --file SRC.c --func FUNC --hint HINT.c --mode hit|near [--allow FILE] [--quiet]
  cleangate.py --validate --func FUNC --hint HINT.c         (exit 0: the hint exists, reads and defines FUNC; else 2)

Exit status: 0 the function passes, 1 it is rejected (every reason is printed as a `GATE:` line), 2 an error (a missing function or file: the caller
treats it as a rejection, the gate fails closed).

What is compared and checked (the function = its signature and body, comments and string contents blanked):

1. UNCHANGED (mode hit only).  The token sequences of the submitted function and of the hint's function (identifiers, numbers, operators, punctuation;
   whitespace and comments ignored) are compared with difflib; the number of tokens that differ is the larger side of every non-equal run.  <= 2
   differing tokens = "the hint unchanged or nearly so" and is rejected.  Why 2 and not a ratio: a cleanup of an unclean hint always changes more than that
   (it removes a `do { } while (0)`, a temporary or a cast: 4 to 8 tokens or a renamed variable at every use), while a ratio (97 %) would reject the honest
   removal of one 8-token wrapper from a 700-token function.  A relabelled layout or a rename of a variable used once or twice is "nearly so".
   An orchestrator who has reviewed a hint that is clean as it stands lists `FUNC reason` in gate-allow.txt (next to this script, or --allow FILE); that
   skips only this check, never the tells.
   Mode near does not apply it: an improved near-miss is fixed by a change of one or two tokens, and that is the job.
2. TELLS (the marks of permuter output).  Mode hit: any tell rejects.  Mode near: only a tell that the hint's function has too (same kind, same text)
   rejects, so what the worker kept from the permuter is caught and what the worker wrote is not.  Tells marked [c] are allowed when a comment of at
   least 8 characters sits on the same line or on the line before ("the smallest honest oddity" of the hit brief); the others are not:
     do-while-0 [c]   `do { ... } while (0)` (a wrapper that is no loop)
     goto [c]         any `goto`
     const-cond [c]   `if (0)`, `if (1)`, `while (0)` (outside a do-while wrapper), `for (;0;)`, an empty `{ }` block after an if/else
     same-cast [c]    `(T)x` where x is a bare local or parameter declared as T (optionally `(T)(x)`, balanced parentheses; also `(T)(T)`).  A cast of a compound
                      expression (`(u8)(count + 1)`: the sum has the promoted type, the cast narrows it) is NOT judged here; formlint decides those.
     noop-arith [c]   `x + 0`, `x - 0`, `x | 0`, `x ^ 0`, `x << 0`, `x >> 0`, `x * 1`, `x / 1`, `x && 1`, `x || 0`   (the original sometimes needs one: a `+ 0` that
                      keeps a sign-extending halfword reload, committed in st10/walker_and_shots.c)
     unused-local [c] a local that is declared and never used   (the original's frame is sometimes larger than the C needs: `s32 pad[6]` in shl_04/follow_effect.c)
     perm-name        `temp_*`, `var_*`, `phi_*`, `new_var*`, `spNN` (m2c's stack names), `unksp*`, `saved_reg_*`, `M2C_*`, `PERM_*`
     void-zero        `(void)0` / `(void) 0`
     self-assign      `x = x;`
     double-paren     `((x))` around one identifier
   The [c] comment must SAY WHY the original needs the oddity (r2 review, finding 3): at least 8 characters and 3 words on the tell's line or on the line before it,
   with a reason word (original, without, otherwise, because, keeps, needs, frame, reload, ...; REASON in the code).  One extension (r4 review, finding 3): a repeat of
   the SAME operation (the same tell text with whitespace and the variable name normalised: `+ 0` again, `s32 NAME[6]` again) up to 3 lines below a tell that has its own
   explaining comment is covered by that comment.  The window is anchored at the commented tell and never moves: a tell excused only as a repeat does not extend it, and
   another kind of oddity, or another operation of the same kind, is not covered by someone else's comment.  An unexplained oddity stays rejected, and so does a comment such as `/* ok */` or `/* TODO */`.
   (`argN` parameter names are not a tell: 60,000 uses in the committed overlays.  The hit brief asks for real names; the unchanged check keeps a layout-only
   change from passing, and a human reviews the rest: this gate is a mechanical barrier against the shortcuts, not a code review.)
Env: GATE_ALLOW (default gate-allow.txt next to this file)."""
import argparse
import difflib
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
PRIM = r"(?:s8|u8|s16|u16|s32|u32|s64|u64|sint8|uint8|sint16|uint16|sint32|uint32|int|char|short|long|float|double|void|size_t|bool)"
UNCHANGED_MAX = 2          # tokens


def blank(text):
    """-> (code, comments): comments and string/char literal contents blanked (same length, newlines kept); comments = [(start, end, text)]"""
    out = list(text)
    comments = []
    i, n = 0, len(text)
    while i < n:
        c = text[i]
        if text.startswith("/*", i):
            j = text.find("*/", i + 2)
            j = n if j < 0 else j + 2
            comments.append((i, j, text[i:j]))
            for k in range(i, j):
                if out[k] != "\n":
                    out[k] = " "
            i = j
        elif text.startswith("//", i):
            j = text.find("\n", i)
            j = n if j < 0 else j
            comments.append((i, j, text[i:j]))
            for k in range(i, j):
                out[k] = " "
            i = j
        elif c in "\"'":
            j = i + 1
            while j < n and text[j] != c:
                j += 2 if text[j] == "\\" else 1
            for k in range(i + 1, min(j, n)):
                if out[k] != "\n":
                    out[k] = " "
            i = j + 1
        else:
            i += 1
    return "".join(out), comments


def match_close(code, i, open_c, close_c):
    """index of the bracket that closes the one at code[i], or -1"""
    depth = 0
    for k in range(i, len(code)):
        if code[k] == open_c:
            depth += 1
        elif code[k] == close_c:
            depth -= 1
            if depth == 0:
                return k
    return -1


def find_function(code, name):
    """(start, end) of the definition of `name` (signature through the closing brace) in the blanked code, or None"""
    for m in re.finditer(r"(?m)^[A-Za-z_][^;{}()\n]*?\b" + re.escape(name) + r"\s*\(", code):
        p = match_close(code, m.end() - 1, "(", ")")
        if p < 0:
            continue
        q = p + 1
        while q < len(code) and code[q] in " \t\r\n":
            q += 1
        if q < len(code) and code[q] == "{":
            e = match_close(code, q, "{", "}")
            if e > 0:
                return m.start(), e + 1
    return None


TOKEN = re.compile(r"0[xX][0-9A-Fa-f]+[uUlL]*|\d+[uUlL]*|[A-Za-z_]\w*|\"[^\"]*\"|'[^']*'|<<=|>>=|\+\+|--|->|<<|>>|<=|>=|==|!=|&&|\|\||[-+*/%&|^]=|\S")


def tokens(code):
    return TOKEN.findall(code)


def norm_type(t):
    t = re.sub(r"\b(?:register|volatile|const|static)\b", " ", t)
    t = re.sub(r"\s*\*\s*", "*", t)
    return re.sub(r"\s+", " ", t).strip()


def declared(code, start, end):
    """name -> normalized type of the parameters and the simple locals of the function code[start:end]"""
    d = {}
    amb = set()                                          # names declared with different types in different block scopes: not judged (the scan is scope-blind)

    def put(nm, ty):
        if nm in d and d[nm] != ty:
            amb.add(nm)
        d[nm] = ty

    f = code[start:end]
    po = f.index("(")
    pc = match_close(f, po, "(", ")")
    for part in f[po + 1:pc].split(","):
        part = part.strip()
        m = re.match(r"^(.*?[\s\*])(\w+)\s*(?:\[[^\]]*\])?$", part)
        if m and part != "void":
            put(m.group(2), norm_type(m.group(1)))
    body = f[pc + 1:]
    decl = re.compile(r"(?m)^[ \t]*((?:(?:register|volatile|const)\s+)*(?:" + PRIM + r"|[A-Z]\w*|struct\s+\w+))(?:\s+(\**)\s*|\s*(\*+)\s*)(\w+)\s*(\[[^\]]*\])?\s*(?:=[^;]*)?;[ \t]*$")
    for m in decl.finditer(body):
        put(m.group(4), norm_type(m.group(1) + (m.group(2) or m.group(3) or "")))
    multi = re.compile(r"(?m)^[ \t]*((?:(?:register|volatile|const)\s+)*(?:" + PRIM + r"|[A-Z]\w*))\s+(\w+(?:\s*,\s*\w+)+)\s*;[ \t]*$")
    for m in multi.finditer(body):
        for nm in re.split(r"\s*,\s*", m.group(2)):
            put(nm, norm_type(m.group(1)))
    for nm in amb:
        del d[nm]
    return d


REASON = re.compile(r"original|without|otherwise|because|\bso\b|keeps?\b|needs?\b|needed|requires?|required|must|frame|stack|pad|reload|sign.?ext|lhu|lh\b|"
                    r"schedul|prologue|epilogue|register|codegen|compiles?|compiler|delay.?slot|match|differs?|instead|else|would|wrap", re.I)
WINDOW = 1                  # lines above the tell's own line that a comment may sit on


def says_why(ctext):
    body = re.sub(r"^/[*/]+|\*+/$", "", ctext).strip()
    return len(body) >= 8 and len(body.split()) >= 3 and bool(REASON.search(body))


def comment_near(text, comments, pos, end=None):
    """True when a comment that says why (>= 8 characters, >= 3 words, a reason word) touches the line of pos (through the line of `end` for a tell that spans lines) or the WINDOW lines before it"""
    ls = text.rfind("\n", 0, pos) + 1                       # start of the tell's line
    pls = ls
    for _ in range(WINDOW):
        pls = text.rfind("\n", 0, max(pls - 1, 0)) + 1       # start of the line before
    le = text.find("\n", end if end is not None else pos)
    le = len(text) if le < 0 else le
    for s, e, ctext in comments:
        if s < le and e > pls and says_why(ctext):
            return True
    return False


GROUP = 3                   # lines: a repeat of the SAME operation this close below a tell with its own explaining comment is covered by that comment


def opsig(text, tel):
    """the operation a tell performs, for the repeat rule: its text with whitespace and the variable name normalised.
    noop-arith: the operator and the constant (`+0`); unused-local: the declaration line with the name as NAME (`s32 NAME[6];` is not `s32 NAME;`);
    same-cast: the type; goto: the word; every other kind: its key (it already names the operation)."""
    kind, key, pos = tel[0], tel[1], tel[2]
    if kind == "unused-local":
        text = blank(text)[0]                           # the declaration without its explaining comment (same length, so pos still fits)
        ls = text.rfind("\n", 0, pos) + 1
        le = text.find("\n", pos)
        line = text[ls:len(text) if le < 0 else le]
        return kind + " " + re.sub(r"\s+", " ", re.sub(r"\b" + re.escape(key.split(" ", 1)[1]) + r"\b", "NAME", line)).strip()
    if kind == "goto":
        return "goto"
    if kind == "same-cast":
        return re.sub(r"\s+", " ", key.rsplit(" ", 1)[0])
    return re.sub(r"\s+", " ", key)


def unexplained(text, comments, tl):
    """the tells of `tl` (output of tells(), source order) that no comment excuses: an exemptable tell with a comment that says why on its line or the line before (an
    ANCHOR), or a repeat of the same operation (opsig) within GROUP lines after an anchor (`sp28[0] = ... + 0; ... sp28[2] = ... + 0;` under one explaining comment).
    Only a tell with its own comment is an anchor: a tell excused as a repeat never starts a new window, and another kind of oddity (or another operation of the
    same kind, `s32 pad[6]` against `s32 x;`) is never covered by someone else's comment."""
    out, anchors = [], []                               # anchors: (kind, opsig, line) of the tells that carry their own explaining comment
    for tel in sorted(tl, key=lambda x: x[2]):
        kind, key, pos, exempt, snip, end = tel
        line = text.count("\n", 0, pos) + 1
        if exempt:
            if comment_near(text, comments, pos, end):
                anchors.append((kind, opsig(text, tel), line))
                continue
            sig = opsig(text, tel)
            if any(k == kind and sg == sig and 0 <= line - ln <= GROUP for k, sg, ln in anchors):
                continue
        out.append(tel)
    return out


def tells(text, code, comments, start, end):
    """-> list of (kind, key, pos, exemptable, snippet, end-or-None) for the function code[start:end]"""
    out = []
    f = code[start:end]
    base = start

    def add(kind, key, off, exempt, snip, end=None):
        out.append((kind, key, base + off, exempt, snip.strip()[:60], None if end is None else base + end))

    # do { } while (0)
    for m in re.finditer(r"\bdo\b\s*\{", f):
        b = m.end() - 1
        e = match_close(f, b, "{", "}")
        if e < 0:
            continue
        w = re.match(r"\s*while\s*\(\s*\(?\s*0\s*\)?\s*\)\s*;", f[e + 1:])
        if w:
            add("do-while-0", "do-while-0", m.start(), True, f[m.start():m.start() + 40].replace("\n", " "))
    # goto
    for m in re.finditer(r"\bgoto\s+(\w+)", f):
        add("goto", "goto " + m.group(1), m.start(), True, m.group(0))
    # constant conditions
    for m in re.finditer(r"\bif\s*\(\s*[01]\s*\)|\bwhile\s*\(\s*0\s*\)", f):
        if m.group(0).startswith("while") and re.search(r"\}\s*$", f[max(0, m.start() - 6):m.start()]):
            continue                                    # the tail of a do { } while (0) wrapper: reported as do-while-0
        add("const-cond", "const-cond " + re.sub(r"\s+", "", m.group(0)), m.start(), True, m.group(0))
    for m in re.finditer(r"\bfor\s*\([^;)]*;\s*0\s*;", f):
        add("const-cond", "const-cond for", m.start(), True, m.group(0))
    for m in re.finditer(r"\b(?:if\s*\([^()]*(?:\([^()]*\)[^()]*)*\)|else)\s*\{\s*\}", f):
        add("const-cond", "const-cond empty-block", m.start(), True, m.group(0).replace("\n", " "), m.end())
    # permuter / m2c names
    for m in re.finditer(r"\b(?:(?:temp|var|phi)_\w+|new_var\d*|sp[0-9A-F]{1,3}|unksp\w*|saved_reg_\w+|M2C_\w+|PERM_\w+)\b", f):
        add("perm-name", "perm-name " + m.group(0), m.start(), False, m.group(0))
    # (void)0
    for m in re.finditer(r"\(\s*void\s*\)\s*\(?\s*0\s*\)?", f):
        add("void-zero", "void-zero", m.start(), False, m.group(0))
    # no-op arithmetic
    for m in re.finditer(r"(?<=[\w\)\]])\s*(?:[-+|^]|<<|>>|\|\|)\s*0(?![\w.xX])", f):
        add("noop-arith", "noop-arith " + re.sub(r"\s+", "", m.group(0)), m.start(), True, f[max(0, m.start() - 10):m.end()].replace("\n", " "))
    for m in re.finditer(r"(?<=[\w\)\]])\s*(?:\*|/|&&)\s*1(?![\w.xX])", f):
        add("noop-arith", "noop-arith " + re.sub(r"\s+", "", m.group(0)), m.start(), True, f[max(0, m.start() - 10):m.end()].replace("\n", " "))
    # x = x;
    for m in re.finditer(r"(?<![\w.>\]])(\w+)\s*=\s*\1\s*;", f):
        add("self-assign", "self-assign " + m.group(1), m.start(), False, m.group(0))
    # ((x))
    for m in re.finditer(r"\(\s*\(\s*\w+\s*\)\s*\)", f):
        if re.search(r"\b(?:if|while|for|switch|sizeof)\s*$", f[:m.start()]):
            continue
        add("double-paren", "double-paren", m.start(), False, m.group(0))
    # casts to the declared type: only a BARE variable (optionally in balanced parentheses) is judged; a compound operand is formlint's
    d = declared(code, start, end)
    for m in re.finditer(r"\(\s*([A-Za-z_][\w\s]*?\s*\**)\s*\)\s*((?:\(\s*)*)([A-Za-z_]\w*)\b((?:\s*\))*)(?!\s*(?:->|\.|\[|\(|\+\+|--))", f):
        if m.group(2).count("(") != m.group(4).count(")"):
            continue                                    # `(u8)(count + 1)` (the identifier is only the start of the operand) or `(u8)(count`: not a bare variable
        t = norm_type(m.group(1))
        if m.group(3) in d and d[m.group(3)] == t and t:
            add("same-cast", "same-cast " + t + " " + m.group(3), m.start(), True, m.group(0))
    for m in re.finditer(r"\(\s*([A-Za-z_][\w\s]*?\s*\**)\s*\)\s*\(\s*\1\s*\)", f):
        add("same-cast", "same-cast double " + norm_type(m.group(1)), m.start(), True, m.group(0))
    # unused locals
    po = f.index("(")
    pc = match_close(f, po, "(", ")")
    params = {p for p in re.findall(r"(\w+)\s*(?:\[[^\]]*\])?\s*(?:,|$)", f[po + 1:pc])}
    for nm in d:
        if nm in params:
            continue
        if len(re.findall(r"\b" + re.escape(nm) + r"\b", f[pc:])) <= 1:
            m = re.search(r"\b" + re.escape(nm) + r"\b", f[pc:])
            add("unused-local", "unused-local " + nm, pc + (m.start() if m else 0), True, nm)
    return out


def load_function(path, name):
    text = open(path, errors="replace").read()
    code, comments = blank(text)
    r = find_function(code, name)
    if r is None:
        return None
    return text, code, comments, r[0], r[1]


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--file")
    ap.add_argument("--func", required=True)
    ap.add_argument("--hint", required=True)
    ap.add_argument("--mode", choices=("hit", "near"))
    ap.add_argument("--validate", action="store_true", help="only check that --hint exists, is readable and defines --func (install25.sh checks every manifest entry this way)")
    ap.add_argument("--allow", default=os.environ.get("GATE_ALLOW", os.path.join(HERE, "gate-allow.txt")))
    ap.add_argument("--quiet", action="store_true")
    a = ap.parse_args()
    if a.validate:
        try:
            ok = load_function(a.hint, a.func) is not None
        except OSError as e:
            print(f"GATE: {a.func}: cannot read {e.filename}: {e.strerror}")
            return 2
        if not ok:
            print(f"GATE: {a.func}: no definition of {a.func} in the hint {a.hint}")
            return 2
        return 0
    if not a.file or not a.mode:
        ap.error("--file and --mode are required (except with --validate)")
    try:
        sub = load_function(a.file, a.func)
        hint = load_function(a.hint, a.func)
    except OSError as e:
        print(f"GATE: {a.func}: cannot read {e.filename}: {e.strerror}")
        return 2
    if sub is None:
        print(f"GATE: {a.func}: no definition of {a.func} in {a.file}")
        return 2
    if hint is None:
        print(f"GATE: {a.func}: no definition of {a.func} in the hint {a.hint}")
        return 2
    stext, scode, scomm, s0, s1 = sub
    htext, hcode, hcomm, h0, h1 = hint
    reasons = []
    # 1. unchanged
    allowed = set()
    if os.path.exists(a.allow):
        allowed = {l.split()[0] for l in open(a.allow) if l.strip() and not l.startswith("#")}
    if a.mode == "hit":
        st, ht = tokens(scode[s0:s1]), tokens(hcode[h0:h1])
        sm = difflib.SequenceMatcher(None, ht, st, autojunk=False)
        changed = sum(max(i2 - i1, j2 - j1) for op, i1, i2, j1, j2 in sm.get_opcodes() if op != "equal")
        if changed <= UNCHANGED_MAX and a.func not in allowed:
            reasons.append(f"the function is the permuter's hint {'unchanged' if changed == 0 else 'with only %d token(s) different' % changed}: clean it up (the hit brief, \"Cleaning a hit\"), do not queue the hint")
    # 2. tells
    stells = tells(stext, scode, scomm, s0, s1)
    htells = tells(htext, hcode, hcomm, h0, h1)
    hkeys = {(k, key) for k, key, _, _, _, _ in htells}
    for kind, key, pos, exempt, snip, end in unexplained(stext, scomm, stells):
        if a.mode == "near" and (kind, key) not in hkeys:
            continue
        line = stext.count("\n", 0, pos) + 1
        need = " (allowed only with a comment saying why, on that line or the line before)" if exempt else ""
        reasons.append(f"line {line}: {kind}: `{snip}`{need}")
    if reasons:
        if not a.quiet:
            print(f"GATE: {a.func} ({a.mode} hint): REJECTED")
            for r in reasons:
                print(f"GATE:   {r}")
        return 1
    if not a.quiet:
        print(f"GATE: {a.func} ({a.mode} hint): ok")
    return 0


if __name__ == "__main__":
    sys.exit(main())
