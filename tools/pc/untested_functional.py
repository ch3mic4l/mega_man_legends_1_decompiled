#!/usr/bin/env python3
"""FUNCTIONAL functions and the functional test (src/pc/functest/) that covers each, or none.

The function list comes from the build's own parser, `tools/progress.py` (`preprocess`, `c_source_text`, `top_level`): every unit of
objdiff.json is run through the real cpp twice, as the matching build and with `-DNON_MATCHING`. A FUNCTIONAL function is one that is
INCLUDE_ASM in the first and C in the second and is a function symbol of the unit's expected object (its size comes from there). A
*helper* is a C definition the NON_MATCHING build has and the object does not (a `static` piece of a FUNCTIONAL body, `Bdc8_clear`); it is
listed too, with no size. The `$sp` helpers still asm (st14 St14_spawn_crossing_fx/St14_stop_at_crossing_fx_tail, st13 func_8010D9F8) are never listed; the main
pair Stack_switch_high/Stack_restore_high is FUNCTIONAL with a test since m7-stayasm1 and is listed like any other.

Each one gets a class:
  tested    the runner's active registry (`tests[]` of src/pc/functest/main.c after cpp) has an entry `name` or `<unit>_name`
            (`main_name` or `name` for main), or reached fixture code calls its PC symbol (`<unit>__name` for an overlay, `name` for
            main, or `__real_<symbol>`), or a pointer to it flows into a call, or a called entry of a table holds it and it is no
            family member. A function the test build replaces (`--wrap`, FUNCTEST_DOUBLES, FUNCTEST_OVL_DOUBLES in
            tools/pc/configure_pc.py) counts only by the registry, `__real_` or FUNCTEST_REAL_ALIAS: a plain call reaches the wrapper
            or the double. Only an externally linked definition counts: a `static` one has internal linkage, no registry name or
            fixture symbol reaches it (coverage is keyed by translation unit and name).
  family    a family member (tools/families.py: the same masked asm) whose only fixture evidence is a called entry of a table (an
            exercised family dispatch table: the fixture runs every overlay's copy through it). The same C as a tested member is no
            credit: that member's test runs another overlay's copy, with its own bindings (such a member stays untested, with a note).
  caller    a `static` helper with no symbol of its own in the object, called (directly or through other helpers) by a tested, family or
            caller function of its own translation unit: its caller's test runs it.
  untested  everything else.
A fixture is any .c of src/pc/functest/ except the runner and wraps (main.c, wraps.c); each, and the runner, is run through host cpp
with the functest build's flags (tools/pc/configure_pc.py), so a `#define` nobody expands and code under `#if 0` are gone. The walk
starts at the entry function of each active registry row, the one externally linked fixture definition of that name (none, or several:
no entry). From a reached body only calls count: `f(...)`, `(*p)(...)`, `t[i](...)`, `s.f(...)`, `s->f(...)`. The default is no
credit: a value credits only through the forms below, all of which the resolver fully recognises, and anything else it meets on the
way withdraws the credit:
  callee    a definition in its own TU, else the one TU that exports it (a static is reached only from its own TU); a name with no
            fixture definition is a reference (the code under test).
  writes    an object (local, parameter or file-scope pointer, table or struct) is written only by its declaration's initialiser or a
            plain store `x = v`, `x[K] = v`, `x.m = v`, `x->m = v`. Any other assignment-like token touching it (a parenthesised or
            dereferenced target such as `(p) = f` or `*(&p) = f`, a compound `p += 0`), `++`/`--` on it in any position, `&` of it
            (bitwise `&` included), or passing it bare to any call other than the invocation itself (`memcpy(&p, ...)`, `set(&p)`,
            `fill(t)`) withdraws all its credit. For a file-scope object this holds across every fixture function and every
            file-scope initialiser (`static Fn **pp = &g;`). An object declared const itself (`Fn *const t[]`, `const S s`, not
            merely a pointer to const) keeps its credit when it is passed or aliased.
  alias     a table or struct named bare anywhere (copied as `q = t`, passed, cast) credits no entry and no member, unless it is
            const itself: its entries could be written through the copy.
  pointer   a pointer credits only through its one source: a pointer with more than one assignment (initialiser included) credits
            nothing. A parameter stands for the arguments of every reached call site, unless its body writes it. A value is a
            function name, `&` of one, a cast of one or either arm of `?:`; a pointer passed to production or runtime code, returned
            by a call or computed by arithmetic credits nothing, and a cast of a table or struct (`(Fn **)t`) credits no entry.
  index     a table entry is credited only when the index provably selects it: an integer literal (`[K] =` designators kept; an
            entry no initialiser position holds credits nothing), or the variable of a proven loop round the call:
            `for ([T] i = A; i < B; i++)` (or `<=`, `!=` with A <= B, `++i`, `i += 1`), A an integer literal, B a bare integer
            literal after cpp (grouping parentheses allowed) or `< __ft_countof_X` of a one-dimensional table whose initialiser has
            no designators or elided entries; a cast bound (`(unsigned char)257`), a macro expanding to an expression and any other
            bound credit nothing. The counter is `int`, `signed` or `unsigned` (`int`): so typed in the header, or else in its
            nearest lexical binding at the loop, innermost first among the blocks open there (the body of an if, else, switch,
            while or do is one) and the headers of the `for` loops round it (a closed block, or a `for` whose body has ended,
            binds nothing). That binding must be a declaration of type words and qualifiers only, alone or in a list as in
            `unsigned a, i;`, not under `*` or `[]`, with exactly that head. When it is any other declaration, or a statement that
            may be one and names the counter (`Bit i;`, `Bit (i);`, `struct S i;`), or when the body binds the counter nowhere (a
            parameter, a global, a macro), no entry is credited and no outer declaration is read: a `char`, `short`, `_Bool`,
            `register`, `volatile` or typedef'd counter credits nothing. The body has no break, continue, return,
            goto or label, no write to the variable and no `&` of it, and the call is in the loop's straight-line statements (no if,
            switch, while, `?:` or unproven loop round it). Every use of the counter's name in the body (a member `s.i` is none)
            must be a plain expression use (no C word in it but a cast's and an unparenthesised `sizeof`): in an expression
            statement, the condition of an if, switch, while or do, a clause of a `for` header, or the initialiser of a
            declaration with no brace, not a typedef, none of whose declarators names it (`unsigned k = i;`). A statement naming
            it that is or may be a declaration otherwise (a typedef, an enumerator, a struct or union member, a nested
            function's parameter, a `for` header declaration, a declarator as in `unsigned k = 0, i;`, `Bit (i);`), a label,
            case or goto, a statement expression, an unevaluated operand naming it, any typeof in the body, or any other form
            credits no entry through that loop.
            A parameter index takes the literal or proven-loop arguments of its call sites, if its body never writes it
            and the read is unconditional. Any other index (`i = 0; t[i]()`, a pointer to an entry such as `p = &t[i]`) credits
            no entry.
  member    a struct member is credited only through a designated initialiser (`.m = f`) or a store to that member (`r.m = f`);
            a positional initialiser, a nested chain (`a.b.c()`, `a[i].b[j]()`) and a member of a pointer with several sources
            credit nothing.
Naming without calling (`(void)p`, `(void)helper`, `(void)table`, an unused initialiser), a prototype, `sizeof` and `__typeof__` reach
nothing. Shadowing is ignored, except for a loop counter's binding and its uses in the loop's body (index).

Reachability: a call (helper edges included) is recorded and resolved only where it is executable; a store in dead code sources
nothing but still counts as a write of its target. A loop's body inherits the flag of the code round it. A condition is evaluated with int32 C arithmetic over plain signed integer literals
(unary and binary operators, `?:`, `,`). Dead code is:
  - an arm whose condition is a constant the tool evaluates: the body of `if (0)`, `while (0)` and `for (; 0;)`, the else arm of
    `if (1)`, the unselected arm of a constant `?:`, the RHS of `&&` after a constant-false LHS and of `||` after a constant-true
    LHS (a `do` body runs once whatever its condition);
  - the statements after an unconditional `return`, `goto`, `break`, `continue`, or an expression that never completes (below)
    in the same block, up to the next label that something live can jump to: a label no live `goto` names (iterated to a fixed
    point; a `case` or `default` of a live switch counts) leaves its code dead too. A `while (1)` or `for (;;)` with no reachable
    `break` kills the code after it.
  - whatever is sequenced after a call to a no-return function (`exit`, `abort`, `longjmp`, `__builtin_unreachable`, ... and any
    fixture function declared `noreturn`/`_Noreturn`), in any evaluated position: a statement, inside parentheses or a cast, a
    comma operand, an assignment's right side, a call's argument, a controlling expression (`if`, `switch`, `while`, `for`,
    `do`). The callee is its name after any redundant parentheses and unary `*`/`&` (`(abort)()`, `((abort))()`, `(*abort)()`,
    `(&abort)()`); any other callee expression that names a no-return function (a member, a subscript, a cast, a call's result,
    a `?:`) may not complete either: when unsure, no credit. Dead after it: the rest of a comma list, the right side of `&&`/`||`, both arms of a `?:`,
    the call it is an argument of, the loop body after its condition, the statements after it. A `?:` middle operand is one whole
    expression, commas included (`0 ? 0, f() : 0` leaves `f()` dead). Operands in no fixed order (a call's arguments, the two
    sides of a binary operator): when one never completes, the others may never run, so they give no credit (`f(x, abort())`).
    A runtime `?:` arm or `&&`/`||` right side that never completes leaves the code after it live: the other path completes.
When unsure, no credit. Unsure means dead: a condition built only from literals, enumerators, casts and `sizeof` that the tool cannot evaluate (an
enumerator, a character or unsigned literal, a cast, a sizeof, a division by zero, an out-of-range result) gives no credit in
either arm, nor after the statement unless every outcome reaches it; the body of a switch on such a constant gives no credit, nor
the code after it; a `goto` in code that is not plainly live makes no label live, and a computed goto none. A condition that names
anything else (a variable, a call) is a runtime condition: both arms stay executable, as does the code after them.
The operands of `sizeof`, `_Alignof`, `__alignof__` and `typeof` are never executed.

Usage:
    tools/pc/untested_functional.py [--untested] [--json] [--fail-on-untested]
    tools/pc/untested_functional.py --check
`--check` (make hygiene, m7-ftcovlint1) reads source only, no build: the game C files that mention NON_MATCHING (`source_units`), the
registry keys, and for the functions no key names the same walk over only the fixtures that can credit them (`check_fixtures`: about
a dozen of the ~1,200; every fixture's stores and taints still count). No sizes, no families (a family member credited by a table is
`tested`); it can miss coverage the full run finds, never credit one the full run does not. Prints the untested rows and one line,
exit 1 if any (~12 s with 16 processes).

Prints a table (unit, file:line, name, size in bytes, class, evidence) and the counts per class; `--untested` lists only the untested ones
(largest first); `--json` prints the rows and counts as JSON. Exit 0; 1 with `--fail-on-untested` if any function is untested; 2 if the
tree cannot be read (no objdiff.json or expected objects: run `make` and `make expected`; a cpp error). Names, paths and sizes only
(docs/legal.md).
"""
import argparse
import bisect
import collections
import concurrent.futures
import json
import os
import re
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(HERE.parent))
sys.path.insert(0, str(HERE))

import progress  # noqa: E402

FUNCTEST_DIR = "src/pc/functest"
NOT_FIXTURES = {"main.c", "wraps.c", "wraps.h", "functest.h"}
CLASSES = ("tested", "family", "caller", "untested")
# the `$sp` helpers still asm, never listed (user 2026-10-30; reversed 2026-11-07: they get C, the main pair since m7-stayasm1)
SP_HELPERS = {("st14", "St14_spawn_crossing_fx"), ("st14", "St14_stop_at_crossing_fx_tail"), ("st13", "func_8010D9F8")}
REGISTRY_RE = re.compile(r'\{\s*"([^"]+)"\s*,\s*(functest_\w+)\s*\}')
COMMENT_RE = re.compile(r"/\*.*?\*/|//[^\n]*", re.S)
STRING_RE = re.compile(r'"(?:[^"\\\n]|\\.)*"|\'(?:[^\'\\\n]|\\.)*\'')
IDENT_RE = re.compile(r"\b[A-Za-z_]\w*\b")
STATIC_RE = re.compile(r"\bstatic\b")


# --- the fixtures --------------------------------------------------------------------------------

TYPEOF_WORDS = frozenset("typeof __typeof__ __typeof".split())   # an unevaluated operand that may declare a name after it
UNEVALUATED_RE = re.compile(r"\b(?:sizeof|_Alignof|__alignof__|typeof|__typeof__|__typeof|__builtin_types_compatible_p|"
                            r"__builtin_offsetof|_Static_assert)\s*\(")
MEMBER_RE = re.compile(r"(?:\.|->)\s*[A-Za-z_]\w*")
C_WORDS = frozenset("auto break case char const continue default do double else enum extern float for goto if inline int long register "
                    "restrict return short signed sizeof static struct switch typedef union unsigned void volatile while _Bool "
                    "__attribute__ __extension__ __inline__ __restrict __asm__ asm __volatile__ __builtin_va_list".split())


def fixture_flags():
    """The functest build's compiler flags (tools/pc/configure_pc.py: `rt_flags` of the non-sanitized build, then the functest objects' own),
    with the fixture directory on the include path."""
    import configure_pc as c
    return c.PC_FLAGS + c.OWN_WARN + c.RUNTIME_INCLUDES + ["-mcmodel=medium", "-fno-dse", f"-I{FUNCTEST_DIR}"]


def fixture_preprocess(root, rel, flags=None, cc="gcc"):
    """The host cpp output of fixture `rel` (relative to `root`) under the functest flags; ScanError on a cpp error."""
    import subprocess
    cmd = [cc, "-E", *(fixture_flags() if flags is None else flags), rel]
    p = subprocess.run(cmd, cwd=root, capture_output=True, text=True)
    if p.returncode:
        raise progress.ScanError(f"cpp of {rel} failed: {p.stderr.strip()[:400]}")
    return p.stdout


def project_text(cpp_output):
    """The part of cpp output that comes from the tree's own files (relative paths: the fixture, its headers, include/, src/); the
    system headers (absolute paths, `<built-in>`) and the `#` lines are left out."""
    out, keep = [], True
    for line in cpp_output.split("\n"):
        if line.startswith("#"):
            m = progress.LINEMARKER_RE.match(line)
            if m:
                f = m.group(1)
                keep = not f.startswith(("/", "<"))
            continue
        if keep:
            out.append(line)
    return "\n".join(out)


def _skip_group(text, i, open_ch, close_ch):
    """The index just past the group that opens at text[i] (strings already blanked)."""
    depth = 0
    for j in range(i, len(text)):
        if text[j] == open_ch:
            depth += 1
        elif text[j] == close_ch:
            depth -= 1
            if depth == 0:
                return j + 1
    return len(text)


def strip_unevaluated(text, keep_members=False, holes=None):
    """`text` without the operands of sizeof/typeof/__builtin_types_compatible_p/_Static_assert... (they name a function without
    running it) and, unless `keep_members`, without member names (`.f`, `->f`: a field, not a symbol). `holes`, a list, gets
    (offset in the result, the identifiers of the operand) of each operand dropped (with `keep_members` only)."""
    out, i, at = [], 0, 0
    for m in UNEVALUATED_RE.finditer(text):
        if m.start() < i:
            continue
        out.append(text[i:m.start()])
        at += m.start() - i
        i = _skip_group(text, m.end() - 1, "(", ")")
        if holes is not None:
            holes.append((at, frozenset(IDENT_RE.findall(text[m.start():i]))))
        out.append(" ")
        at += 1
    out.append(text[i:])
    return "".join(out) if keep_members else MEMBER_RE.sub(" ", "".join(out))


def _header_name(header):
    """The name a function definition's header declares (the identifier before its last parenthesised group), else None."""
    h = re.sub(r"\b(?:__attribute__|__asm__|asm)\s*$", "", header.rstrip())
    while True:                                   # drop trailing attributes / asm labels
        m = re.search(r"\b(?:__attribute__|__asm__|asm)\s*\(", h)
        if not m:
            break
        end = _skip_group(h, m.end() - 1, "(", ")")
        if h[end:].strip():
            break
        h = h[:m.start()].rstrip()
    if not h.endswith(")"):
        return None
    depth = 0
    for j in range(len(h) - 1, -1, -1):
        if h[j] == ")":
            depth += 1
        elif h[j] == "(":
            depth -= 1
            if depth == 0:
                m = re.search(r"([A-Za-z_]\w*)\s*$", h[:j])
                return m.group(1) if m else None
    return None


def _decl_name(decl):
    """The name an object declarator declares: `(*name)` of a function pointer, else the last identifier outside brackets and
    attributes (a struct body in the type is no declarator)."""
    while True:
        d = re.sub(r"\{[^{}]*\}", " ", decl)
        if d == decl:
            break
        decl = d
    m = re.search(r"\(\s*\*\s*(?:const\s+)?([A-Za-z_]\w*)", decl)
    if m:
        return m.group(1)
    d = re.sub(r"\[[^\]]*\]", " ", decl)
    d = re.sub(r"\b__attribute__\s*\(\(.*?\)\)", " ", d, flags=re.S)
    names = re.findall(r"[A-Za-z_]\w*", d)
    return names[-1] if names else None


def file_scope(code, heads=None, decls=None):
    """{name: (static, [(kind, text)])} of the file-scope definitions of preprocessed `code` (strings blanked): kind "function" with its
    body, or "object" with its initialiser. Declarations without a body or initialiser define nothing; given dicts, `heads` gets each
    definition's header (the text before its body or `=`) and `decls` {name: static} of the object declarations with no initialiser
    (`extern T *p;`, `static T t;`: no prototype, no typedef)."""
    defs = {}

    def add(kind, name, header, text):
        if name:
            if heads is not None:
                heads[name] = header
            static = re.search(r"\bstatic\b", header) is not None
            old = defs.get(name)
            defs[name] = (static if old is None else old[0] and static, (old[1] if old else []) + [(kind, text)])

    stmt_start, i, n = 0, 0, len(code)
    while i < n:
        ch = code[i]
        if ch == "(":
            i = _skip_group(code, i, "(", ")")
            continue
        if ch == ";":
            stmt = code[stmt_start:i]
            eq = _top_eq(stmt)
            if eq >= 0:
                add("object", _decl_name(stmt[:eq]), stmt[:eq], stmt[eq + 1:])
            elif decls is not None and not re.search(r"\btypedef\b", stmt) and _header_name(stmt) is None:
                name = _decl_name(stmt)
                if name and name not in C_WORDS:
                    decls[name] = decls.get(name, True) and re.search(r"\bstatic\b", stmt) is not None
            stmt_start = i = i + 1
            continue
        if ch == "{":
            end = _skip_group(code, i, "{", "}")
            stmt = code[stmt_start:i]
            eq = _top_eq(stmt)
            if eq >= 0:                           # an initialiser: runs to the `;` (a later declarator's text joins it)
                j = end
                while j < n and code[j] != ";":
                    j = _skip_group(code, j, "(", ")") if code[j] == "(" else (_skip_group(code, j, "{", "}") if code[j] == "{" else j + 1)
                add("object", _decl_name(stmt[:eq]), stmt[:eq], code[eq + stmt_start + 1:j])
                stmt_start = i = j + 1
                continue
            name = _header_name(stmt)
            if name:                              # a function definition
                add("function", name, stmt, code[i + 1:end - 1])
                stmt_start = i = end
                continue
            i = end                               # a struct/union/enum body: part of the declaration that goes on
            continue
        i += 1
    return defs


def _top_eq(stmt):
    """The index of the first `=` of `stmt` outside parentheses and brackets, else -1."""
    depth = 0
    for j, ch in enumerate(stmt):
        if ch in "([{":
            depth += 1
        elif ch in ")]}":
            depth -= 1
        elif ch == "=" and depth == 0 and stmt[j + 1:j + 2] != "=" and stmt[j - 1:j] not in ("!", "<", ">", "="):
            return j
    return -1


def runner_registrations(root, flags=None, cc="gcc"):
    """{registry name: entry function} of the runner's active `tests[]` (src/pc/functest/main.c run through host cpp with the
    functest flags, so a row under `#if 0` or in a comment is gone); ScanError if main.c has no single `tests` initialiser."""
    text = project_text(fixture_preprocess(root, f"{FUNCTEST_DIR}/main.c", flags, cc))
    blanked = STRING_RE.sub(lambda m: m.group(0)[0] + " " * (len(m.group(0)) - 2) + m.group(0)[-1], text)
    found = [t for kind, t in file_scope(blanked).get("tests", (False, []))[1] if kind == "object"]
    if len(found) != 1 or blanked.count(found[0]) != 1:
        raise progress.ScanError(f"{FUNCTEST_DIR}/main.c: no single `tests` initialiser after cpp")
    off = blanked.find(found[0])
    return dict(REGISTRY_RE.findall(text[off:off + len(found[0])]))


# --- the walk: calls and function-pointer flows --------------------------------------------------

TOKEN_RE = re.compile(r'""|[A-Za-z_]\w*|\d[\w.]*|\.\.\.|->|<<=|>>=|[-+*/%&|^!=<>]=|&&|\|\||\+\+|--|<<|>>|\S')
OPEN, CLOSE = {"(": ")", "[": "]", "{": "}"}, {")": "(", "]": "[", "}": "{"}
DECL_OK_BEFORE = frozenset({"return", "case", "else", "do", "__extension__"})   # a word before a call that is no declaration
MAX_VISITS = 64                                    # resolutions of one name in one context (an index that grows round a cycle)
ASSIGN_OPS = frozenset("= += -= *= /= %= &= |= ^= <<= >>=".split())
CONTROL = frozenset("if else switch case default ? && || break continue return goto while for do".split())


def _is_ident(t):
    return t[:1].isalpha() or t[:1] == "_"


def _matches(toks):
    """{index of an opener or closer: index of its partner} (unbalanced ones have none)."""
    out, stack = {}, []
    for i, t in enumerate(toks):
        if t in OPEN:
            stack.append(i)
        elif t in CLOSE:
            while stack and toks[stack[-1]] != CLOSE[t]:
                stack.pop()
            if stack:
                j = stack.pop()
                out[i], out[j] = j, i
    return out


def _split(toks, match, lo, hi):
    """The top-level comma-separated parts of toks[lo:hi] (tuples; an empty last part dropped)."""
    parts, start = [], lo
    for i in _comma_cuts(toks, match, lo, hi):
        parts.append(tuple(toks[start:i]))
        start = i + 1
    if start < hi:
        parts.append(tuple(toks[start:hi]))
    return parts


def _comma_cuts(toks, match, a, b):
    """The comma operators and separators at the top level of toks[a:b]: outside every bracket pair and every `?`...`:` middle
    operand (`c ? x, y : z` is one operand; nested `?`/`:` pairs counted, a `:` with no open `?`, a bit-field's, ignored)."""
    cuts, depth, k = [], 0, a
    while k < b:
        t = toks[k]
        if t == "?":
            depth += 1
        elif t == ":" and depth:
            depth -= 1
        elif t == "," and not depth:
            cuts.append(k)
        k = match[k] + 1 if t in OPEN and k in match else k + 1
    return cuts


def _int(tok):
    try:
        return int(tok.rstrip("uUlL"), 0)
    except ValueError:
        return None


def _index(toks):
    """An index expression: {its value} for an integer literal, else the empty set (an index nothing is proven for)."""
    v = _int(toks[0]) if len(toks) == 1 else None
    return frozenset() if v is None else frozenset({v})


DEEP = "?"                                         # the member of a chain past `base[i].m` (`a.b.c`, `a.t[1]`, `a[1][2]`)


def _chain(toks, match, j):
    """(the tokens of the index right after the base or None, the member name or None, the index past the postfix chain from
    toks[j]). A chain longer than `base[i].m` has member DEEP, which no store or initialiser element supplies."""
    idx = field = None
    if j < len(toks) and toks[j] == "[" and j in match:
        idx, j = tuple(toks[j + 1:match[j]]), match[j] + 1
    steps = 0
    while j < len(toks):
        if toks[j] == "[" and j in match:
            j, field, steps = match[j] + 1, DEEP, steps + 1
        elif toks[j] in (".", "->") and j + 1 < len(toks) and _is_ident(toks[j + 1]):
            field, j, steps = toks[j + 1], j + 2, steps + 1
        else:
            break
    return idx, DEEP if steps > 1 else field, j


def _declares(toks, i):
    """True when the call-shaped tokens at toks[i] follow a type (a declaration or prototype, no call)."""
    k = i - 1
    while k >= 0 and toks[k] == "*":
        k -= 1
    return k >= 0 and _is_ident(toks[k]) and toks[k] not in DECL_OK_BEFORE


def _combine(r, c):
    """Two indices applied one after the other (`&t[1]` then `[2]`): None is no index, a set the values it may take."""
    if r is None:
        return c
    if c is None:
        return r
    return frozenset(a + b for a in r for b in c)


COUNTOF_RE = re.compile(r"\bsizeof\s*(?:\(\s*([A-Za-z_]\w*)\s*\)|\b([A-Za-z_]\w*))\s*/\s*"
                        r"sizeof\s*(?:\(\s*([A-Za-z_]\w*)\s*\[\s*0\s*\]\s*\)|\b([A-Za-z_]\w*)\s*\[\s*0\s*\])")
COUNTOF = "__ft_countof_"                          # `sizeof t / sizeof t[0]` becomes one token `__ft_countof_t`
SCALAR_TYPES = frozenset("char short int long signed unsigned float double _Bool u8 u16 u32 s8 s16 s32 uint8 uint16 uint32 "
                         "sint8 sint16 sint32".split())
QUALIFIERS = frozenset("static const volatile extern register auto __extension__".split())
ESCAPES = frozenset("break continue return goto".split())


def _countof(text):
    """`text` with each `sizeof t / sizeof t[0]` (parenthesised or not, the same name twice) as the token `__ft_countof_t`."""
    def sub(m):
        a, b = m.group(1) or m.group(2), m.group(3) or m.group(4)
        return f" {COUNTOF}{a} " if a == b else m.group(0)
    return COUNTOF_RE.sub(sub, text)


def _whole(toks, match, k=0):
    """True when the group that opens at toks[k] closes at the last token."""
    return toks[k:k + 1] in (["("], ["{"], ("(",), ("{",)) and match.get(k) == len(toks) - 1


def _elements(decl, init):
    """The element count of a one-dimensional array declared by tokens `decl` with initialiser tokens `init`, when every top-level
    element is provably one array element: none designated, and each braced or the element type a scalar or pointer (no brace
    elision can fold two into one); `[N]` gives N, `[]` the element count; else None."""
    decl, init = list(decl), list(init)
    dm, im = _matches(decl), _matches(init)
    if not _whole(init, im):
        return None
    br = [k for k, t in enumerate(decl) if t == "["]
    if len(br) != 1 or br[0] not in dm:
        return None
    els = _split(init, im, 1, len(init) - 1)
    if any(el[:1] in (("[",), (".",)) for el in els):
        return None
    words = [t for t in decl[:br[0] - 1] if _is_ident(t) and t not in QUALIFIERS]
    scalar = "*" in decl[:br[0]] or (words and all(t in SCALAR_TYPES for t in words))
    if not scalar and not all(_whole(list(el), _matches(list(el))) and el[0] == "{" for el in els):
        return None
    inner = decl[br[0] + 1:dm[br[0]]]
    if not inner:
        return len(els)
    return _int(inner[0]) if len(inner) == 1 else None


COUNTER_TYPES = frozenset({("int",), ("unsigned",), ("unsigned", "int"), ("signed",), ("signed", "int")})


DECL_WORDS = SCALAR_TYPES | QUALIFIERS


def _declarators(toks, s):
    """Parse the declaration statement `T d1, d2 = x, ...;` starting at toks[s] (T only words of DECL_WORDS, at least one):
    (T, {position of each declarator's name: True when it is plain, no `*` and no `[]`}), else None."""
    e, n = s, len(toks)
    while e < n and _is_ident(toks[e]) and toks[e] in DECL_WORDS:
        e += 1
    if e == s:
        return None
    head, names = tuple(toks[s:e]), {}
    while True:
        plain = True
        while e < n and toks[e] == "*":
            plain, e = False, e + 1
        if e >= n or not _is_ident(toks[e]) or toks[e] in C_WORDS or toks[e] in SCALAR_TYPES:
            return None
        name, e = e, e + 1
        depth = 0
        while e < n and (depth or toks[e] not in (",", ";")):
            if toks[e] == "[" and not depth:
                plain = False
            if toks[e] in ("(", "[", "{"):
                depth += 1
            elif toks[e] in (")", "]", "}"):
                depth -= 1
                if depth < 0:
                    return None
            elif not depth and toks[e] != "=" and e == name + 1:
                return None
            e += 1
        if e >= n:
            return None
        names[name] = plain
        if toks[e] == ";":
            return head, names
        e += 1


NOT_DECL_WORDS = frozenset("return break continue goto sizeof if else for while do switch case default".split())


def _maybe_declaration(toks, s, end):
    """True when the statement toks[s:end] may be a declaration the parser does not read: it opens with a C word other than a
    statement keyword (a type, qualifier, `struct`, `typedef`, `__attribute__`...), or with an identifier followed by an
    identifier, `*` or `(` (`Bit i;`, `Bit *p;`, `Bit (i);`: a typedef name, or a call; told apart only by fail-safe)."""
    t = toks[s]
    if not _is_ident(t):
        return False
    if t in C_WORDS:
        return t not in NOT_DECL_WORDS
    return s + 1 < end and (_is_ident(toks[s + 1]) or toks[s + 1] in ("*", "("))


def _bind(toks, s, end, scope):
    """Record in `scope` (name: type words, or None) the names the statement toks[s:end] declares. A declaration _declarators
    reads binds each declarator: its head T when plain (no `*`, no `[]`), else None. Any other statement that may be a
    declaration binds None to every identifier in it that this scope does not bind yet (a second declaration of a local in
    the same scope is no C, so an earlier binding there stands)."""
    decl = _declarators(toks, s)
    if decl:
        for k, plain in decl[1].items():
            scope[toks[k]] = decl[0] if plain else None
    elif _maybe_declaration(toks, s, end):
        for t in toks[s:end]:
            if _is_ident(t) and t not in C_WORDS:
                scope.setdefault(t, None)


def _binding(env, v):
    """The type words of v's nearest lexical binding in `env` (scopes outermost first), None when that binding is unread or not
    plain, or when the body binds v nowhere (a parameter, a global, a macro)."""
    for scope in reversed(env):
        if v in scope:
            return scope[v]
    return None


def _for_header(toks, match, o, count, env):
    """(variable, lo, hi) of the `for` header group opening at toks[o] when its variable provably takes every value of
    range(lo, hi) in order: `[T] v = A; v < B (or <= B, or != B with A <= B); v++ (++v, v += 1)`, A an integer literal, B a bare
    integer literal or `__ft_countof_t` (with `<`) of an array whose `count(t)` is known (grouping parentheses round that one token
    allowed; a cast, a macro expanding to anything else or any expression is no bound), and v of type int or unsigned (T in the
    header, else the type of v's nearest lexical binding in `env`, see _binding); else None."""
    parts = [], [], []
    k, seg = o + 1, 0
    while k < match[o]:
        if toks[k] in OPEN and k in match:
            parts[seg].extend(toks[k:match[k] + 1])
            k = match[k] + 1
            continue
        if toks[k] == ";":
            seg += 1
            if seg > 2:
                return None
        else:
            parts[seg].append(toks[k])
        k += 1
    init, cond, step = parts
    if len(init) != 3 and tuple(init[:-3]) not in COUNTER_TYPES or len(init) < 3 or init[-2] != "=" or not _is_ident(init[-3]):
        return None
    v, lo = init[-3], _int(init[-1])
    if len(init) == 3 and _binding(env, v) not in COUNTER_TYPES:
        return None
    if lo is None or len(cond) < 3 or cond[0] != v:
        return None
    rest = cond[2:]
    while len(rest) == 3 and rest[0] == "(" and rest[2] == ")":     # grouping parentheses round the one token, nothing else
        rest = rest[1:2]
    if len(rest) != 1:
        return None
    hi = _int(rest[0])
    if hi is None and rest[0].startswith(COUNTOF) and cond[1] == "<":
        hi = count(rest[0][len(COUNTOF):])
    if hi is None:
        return None
    if cond[1] == "<=":
        hi += 1
    elif cond[1] not in ("<", "!=") or (cond[1] == "!=" and lo > hi):
        return None
    if step not in ([v, "++"], ["++", v], [v, "+=", "1"]):
        return None
    return v, lo, hi


def _writes(toks, v):
    """True when toks store to, step or take the address of `v` (a member named `v`, after `.` or `->`, is not `v`)."""
    return any(t == v and not (m and toks[m - 1] in (".", "->"))
               and ((m + 1 < len(toks) and toks[m + 1] in ASSIGN_OPS | {"++", "--"})
                    or (m and toks[m - 1] in ("++", "--", "&"))) for m, t in enumerate(toks))


def _to_semi(toks, match, s, e):
    """The index just past the `;` that ends the statement at toks[s] (groups skipped), at most e."""
    k = s
    while k < e and toks[k] != ";":
        k = match[k] + 1 if toks[k] in OPEN and k in match else k + 1
    return min(k + 1, e)




CAST_WORDS = frozenset("char short int long signed unsigned float double _Bool void const volatile struct union enum "
                       "__extension__".split())       # the C words a plain expression may hold (in a cast's type name)


def _typedef_names(toks, match):
    """The names the `typedef` statements of toks may declare: their identifiers outside braces, brackets (an array size) and
    parameter lists, but a tag. A `( ... )` is a parameter list after a `)`, or after an identifier unless it opens with `*`, `(`,
    __attribute__ or an identifier before `)`, `[` or `(` (a parenthesised declarator); a group read through over-approximates
    (`T (X)` declares X, and so does `F (T)`)."""
    out, k, n = set(), 0, len(toks)
    while k < n:
        if toks[k] != "typedef":
            k += 1
            continue
        end = _to_semi(toks, match, k, n)
        m = k + 1
        while m < end:
            t = toks[m]
            if t in ("{", "[") and m in match:
                m = match[m] + 1
                continue
            if t == "(" and m in match and (toks[m - 1] == ")" or (_is_ident(toks[m - 1]) and toks[m - 1] not in C_WORDS and not (
                    toks[m + 1] in ("*", "(", "__attribute__")
                    or (_is_ident(toks[m + 1]) and toks[m + 1] not in C_WORDS and toks[m + 2] in (")", "[", "("))))):
                m = match[m] + 1
                continue
            if _is_ident(t) and t not in C_WORDS and toks[m - 1] not in ("struct", "union", "enum"):
                out.add(t)
            m += 1
        k = end
    return out


def _top_cut(toks, match, a, b, sep):
    """The indices of the `sep` tokens at the top level of toks[a:b] (outside every bracket pair; a `,` also outside every
    `?`...`:` middle operand, `_comma_cuts`)."""
    if sep == ",":
        return _comma_cuts(toks, match, a, b)
    cuts, k = [], a
    while k < b:
        if toks[k] == sep:
            cuts.append(k)
        k = match[k] + 1 if toks[k] in OPEN and k in match else k + 1
    return cuts


def _plain_expr(toks, a, b, v, types):
    """True when every `v` in toks[a:b] (a member `.v`, `->v` is no `v`) is a plain expression use: the span holds no brace, `;`
    or C word but a cast's (CAST_WORDS) and sizeof (`sizeof x`; a parenthesised operand is gone), and no `v` follows an
    identifier (`Bit i`, `int i` in a parameter list), a `*` after a type word or typedef name (`int *i`), or precedes an
    identifier."""
    occ = [m for m in range(a, b) if toks[m] == v and not (m > a and toks[m - 1] in (".", "->"))]
    if not occ:
        return True
    if any(t in ("{", "}", ";") or (t in C_WORDS and t not in CAST_WORDS and t != "sizeof") for t in toks[a:b]):
        return False
    for m in occ:
        if m > a and _is_ident(toks[m - 1]):
            return False
        r = m - 1
        while r >= a and toks[r] in ("*", "const", "volatile"):
            r -= 1
        if a <= r < m - 1 and (toks[r] in CAST_WORDS or toks[r] in types or (r > a and toks[r - 1] in ("struct", "union", "enum"))):
            return False
        if m + 1 < b and _is_ident(toks[m + 1]):
            return False
    return True


def _plain_uses(toks, match, s, e, v, types):
    """True when every `v` in the statements toks[s:e] is a plain expression use (`_plain_expr`): in an expression statement (one
    that opens with no C word, no typedef name (`types`) and no identifier before an identifier), the condition of an if, switch,
    while or do, the three clauses of a `for` header, a `return`, or the initialisers of a declaration none of whose declarators
    names `v` (`_plain_decl`); any other place (another declaration, an enumerator, a struct member, a typedef, a label, a
    goto, a case) is no plain use."""
    while s < e:
        s = _plain_stmt(toks, match, s, e, v, types)
        if s is None:
            return False
    return True


def _plain_stmt(toks, match, s, e, v, types):
    """The end of the statement at toks[s] when every `v` in it is a plain expression use (`_plain_uses`), else None."""
    t = toks[s]

    def group(k):                                  # the end of a `( ... )` at toks[k], else None
        return match[k] + 1 if k < e and toks[k] == "(" and k in match and match[k] < e else None

    if t == "{":
        return match[s] + 1 if s in match and match[s] < e and _plain_uses(toks, match, s + 1, match[s], v, types) else None
    if t == ";":
        return s + 1
    if t in ("if", "switch", "while"):
        c = group(s + 1)
        if c is None or c >= e or not _plain_expr(toks, s + 2, c - 1, v, types):
            return None
        end = _plain_stmt(toks, match, c, e, v, types)
        if t == "if" and end is not None and end < e and toks[end] == "else":
            end = _plain_stmt(toks, match, end + 1, e, v, types) if end + 1 < e else None
        return end
    if t == "do":
        end = _plain_stmt(toks, match, s + 1, e, v, types) if s + 1 < e else None
        if end is None or end >= e or toks[end] != "while" or (c := group(end + 1)) is None or not c < e or toks[c] != ";":
            return None
        return c + 1 if _plain_expr(toks, end + 2, c - 1, v, types) else None
    if t == "for":
        c = group(s + 1)
        if c is None or c >= e:
            return None
        cuts, k = [], s + 2
        while k < c - 1:
            if toks[k] == ";":
                cuts.append(k)
            k = match[k] + 1 if toks[k] in OPEN and k in match else k + 1
        if len(cuts) != 2 or not all(_plain_expr(toks, a, b, v, types)
                                     for a, b in ((s + 2, cuts[0]), (cuts[0] + 1, cuts[1]), (cuts[1] + 1, c - 1))):
            return None                            # a header declaration that names v is no expression
        return _plain_stmt(toks, match, c, e, v, types)
    if t in ("case", "default", "goto") or (_is_ident(t) and t not in C_WORDS and s + 1 < e and toks[s + 1] == ":"):
        k = s
        while k < e and toks[k] not in (":", ";"):
            k = match[k] + 1 if toks[k] in OPEN and k in match else k + 1
        return min(k + 1, e) if v not in toks[s:k + 1] else None
    end = _to_semi(toks, match, s, e)
    if not any(toks[m] == v and not (m > s and toks[m - 1] in (".", "->")) for m in range(s, end)):
        return end
    if toks[end - 1] != ";":
        return None
    if t == "return":
        s += 1
    elif t in C_WORDS or t in types or (_is_ident(t) and s + 1 < end and _is_ident(toks[s + 1])):
        return end if _plain_decl(toks, match, s, end - 1, v, types) else None
    return end if _plain_expr(toks, s, end - 1, v, types) else None


def _plain_decl(toks, match, s, e, v, types):
    """True when the declaration-like statement toks[s:e] (`;` dropped) names `v` only in plain initialisers: it holds no brace
    and opens with no typedef, and of each of its top-level comma-separated declarators the part before its top-level `=` (the
    specifiers, the declarator) names no `v` and the part after is `_plain_expr`."""
    if toks[s] == "typedef" or any(t in ("{", "}") for t in toks[s:e]):
        return False
    for a, b in zip([s] + [c + 1 for c in _top_cut(toks, match, s, e, ",")], _top_cut(toks, match, s, e, ",") + [e]):
        eq = _top_cut(toks, match, a, b, "=")
        cut = eq[0] if eq else b
        if v in toks[a:cut] or not _plain_expr(toks, cut + 1, b, v, types):
            return False
    return True


def _stmts(toks, match, s, e, loops, count, touched, env):
    """(spans, escapes) of the statements toks[s:e]: the token ranges every run of them runs (straight-line statements), and the
    jumps out of them (break, continue, return, goto, a case label). Proven `for` loops go to `loops`. `env` is the list of
    the scopes open there, outermost first (_bind); the declarations among the statements bind in its last one."""
    spans, esc = [], set()
    while s < e:
        s, sp, es = _stmt(toks, match, s, e, loops, count, touched, env)
        spans += sp
        esc |= es
    return spans, esc


def _stmt(toks, match, s, e, loops, count, touched, env):
    """(end, spans, escapes) of the statement at toks[s] (`_stmts`). A block, and the body of an if, else, switch, while or do,
    opens a scope of its own; a `for` opens one for its header's declaration that lasts to the end of its body."""
    t = toks[s]

    def group(k):                                  # the end of a `( ... )` at toks[k], else None
        return match[k] + 1 if k < e and toks[k] == "(" and k in match and match[k] < e else None

    if t == "{" and s in match and match[s] < e:
        sp, es = _stmts(toks, match, s + 1, match[s], loops, count, touched, env + [{}])
        return match[s] + 1, sp, es
    if t == ";":
        return s + 1, [], set()
    if t in ("if", "switch", "while") and (c := group(s + 1)) is not None and c < e:
        end, _, es = _stmt(toks, match, c, e, loops, count, touched, env + [{}])
        if t == "if" and end < e and toks[end] == "else":
            end, _, es2 = (_stmt(toks, match, end + 1, e, loops, count, touched, env + [{}]) if end + 1 < e
                           else (end + 1, [], set()))
            es |= es2
        return end, [], es - ({"break", "case"} if t == "switch" else {"break", "continue"} if t == "while" else set())
    if t == "do" and s + 1 < e:
        end, sp, es = _stmt(toks, match, s + 1, e, loops, count, touched, env + [{}])
        if end < e and toks[end] == "while" and (c := group(end + 1)) is not None:
            end = _to_semi(toks, match, c, e)
        return end, sp if not es else [], es - {"break", "continue"}
    if t == "for" and (c := group(s + 1)) is not None and c < e:
        header = {}
        if toks[s + 2] != ";":
            _bind(toks, s + 2, _to_semi(toks, match, s + 2, c - 1), header)
        hdr = _for_header(toks, match, s + 1, count, env)
        end, sp, es = _stmt(toks, match, c, e, loops, count, touched, env + [header])
        proven = hdr is not None and not es and not _writes(toks[c:end], hdr[0]) and not touched(hdr[0], c, end)
        if proven:
            loops.append((hdr, sp))
        return end, sp if proven and hdr[2] > hdr[1] else [], es - {"break", "continue"}
    if t in ("case", "default"):
        k = s
        while k < e and toks[k] != ":":
            k = match[k] + 1 if toks[k] in OPEN and k in match else k + 1
        return min(k + 1, e), [], {"case"}
    if _is_ident(t) and t not in C_WORDS and s + 1 < e and toks[s + 1] == ":":
        return s + 2, [], {"goto"}                 # a label: a jump may land here
    end = _to_semi(toks, match, s, e)
    _bind(toks, s, end, env[-1])
    body = set(toks[s:end])
    if t in ESCAPES:
        return end, [], {t}
    if CONTROL & body:
        return end, [], ESCAPES & body
    return end, [(s, end)], set()


def _unconditional(toks, i):
    """True when nothing before toks[i] in its function body is control flow (a `return` opening its own statement aside)."""
    s = i
    while s > 0 and toks[s - 1] not in (";", "{", "}"):
        s -= 1
    return not (CONTROL & set(toks[:s])) and not (CONTROL - {"return"}) & set(toks[s:i])



NORETURN = frozenset("exit _exit _Exit abort quick_exit longjmp _longjmp siglongjmp __builtin_unreachable __builtin_trap "
                     "__builtin_abort __builtin_exit __builtin_longjmp".split())   # no-return functions known by name
NORETURN_WORDS = frozenset("noreturn __noreturn__ _Noreturn".split())
SIZE_WORDS = frozenset("sizeof _Alignof __alignof__".split())    # an unparenthesised operand stays in the tokens
DECL_SKIP = frozenset("__attribute__ __asm__ asm __declspec".split())


def _enumerators(toks, match):
    """The enumerator names of every `enum [tag] { ... }` in toks."""
    out, n = set(), len(toks)
    for i, t in enumerate(toks):
        if t != "enum":
            continue
        j = i + 1
        while j < n:
            if toks[j] in DECL_SKIP and j + 1 < n and toks[j + 1] == "(" and j + 1 in match:
                j = match[j + 1] + 1
            elif _is_ident(toks[j]) and toks[j] not in C_WORDS:
                j += 1
            else:
                break
        if j < n and toks[j] == "{" and j in match:
            out |= {part[0] for part in _split(toks, match, j + 1, match[j]) if part and _is_ident(part[0])}
    return out


def _noreturn_names(toks, match):
    """The functions toks declares no-return (`_Noreturn`, `__attribute__((noreturn))`, `[[noreturn]]`): in each declaration
    holding such a word, the first name (no C word) followed by `(` outside any group."""
    out, n = set(), len(toks)
    for i, t in enumerate(toks):
        if t not in NORETURN_WORDS:
            continue
        a = i
        while a > 0 and toks[a - 1] not in (";", "{", "}"):
            a -= 1
        k = a
        while k < n and toks[k] not in (";", "{"):
            if toks[k] in DECL_SKIP and k + 1 < n and toks[k + 1] == "(" and k + 1 in match:
                k = match[k + 1] + 1
            elif toks[k] in OPEN and k in match:
                k = match[k] + 1
            elif _is_ident(toks[k]) and toks[k] not in C_WORDS and toks[k] not in NORETURN_WORDS and k + 1 < n \
                    and toks[k + 1] == "(":
                out.add(toks[k])
                break
            else:
                k += 1
    return out


class _Bad(Exception):
    pass


BINARY_LEVELS = (("||",), ("&&",), ("|",), ("^",), ("&",), ("==", "!="), ("<", ">", "<=", ">="), ("<<", ">>"), ("+", "-"),
                 ("*", "/", "%"))


def _arith(op, x, y):
    if op in ("/", "%"):
        if y == 0:
            return "U"
        q = abs(x) // abs(y) * (1 if (x < 0) == (y < 0) else -1)       # C truncating division
        r = q if op == "/" else x - y * q
    elif op in ("<<", ">>"):
        if not 0 <= y < 32 or (op == "<<" and x < 0):
            return "U"
        r = x << y if op == "<<" else x >> y
    else:
        r = {"+": lambda: x + y, "-": lambda: x - y, "*": lambda: x * y, "&": lambda: x & y, "|": lambda: x | y,
             "^": lambda: x ^ y, "==": lambda: int(x == y), "!=": lambda: int(x != y), "<": lambda: int(x < y),
             ">": lambda: int(x > y), "<=": lambda: int(x <= y), ">=": lambda: int(x >= y)}[op]()
    return r if -2 ** 31 <= r < 2 ** 31 else "U"


def _apply(op, x, y):
    """x op y over values: an int, "U" (a constant the tool cannot evaluate) or "R" (a runtime value)."""
    if op == "&&":
        if isinstance(x, int):
            return 0 if x == 0 else (int(y != 0) if isinstance(y, int) else y)
        if y == 0:
            return 0
        return "U" if "U" in (x, y) else "R"
    if op == "||":
        if isinstance(x, int):
            return 1 if x else (int(y != 0) if isinstance(y, int) else y)
        if isinstance(y, int) and y:
            return 1
        return "U" if "U" in (x, y) else "R"
    if "R" in (x, y):
        return "R"
    if "U" in (x, y):
        return "U"
    return _arith(op, x, y)


def _cval(toks, match, a, b, enums, holes, types):
    """The value of the expression toks[a:b]: an int (int32 arithmetic on plain decimal/hex literals), "U" for a constant the tool
    cannot evaluate (built from literals, enumerators, casts, sizeof and the like: an unsigned, float, character or out-of-range
    literal, an enumerator, a cast, a sizeof, alignof or offsetof, a division by zero), "R" for a runtime value (it reads a variable,
    calls, assigns a nonzero value)."""
    pending = {k for k, _ in holes if a <= k <= b}       # an unevaluated construct cut out before toks[k]: a constant
    pos = [a]

    def peek():
        return toks[pos[0]] if pos[0] < b else None

    def primary():
        p = pos[0]
        if p in pending:
            pending.discard(p)
            return "U"
        if p >= b:
            raise _Bad
        t = toks[p]
        if t == "(" and p in match and match[p] < b:
            q, close = p + 1, match[p]
            if q < close and toks[q] == "{":
                pos[0] = close + 1
                return "R"                                # a statement expression
            if q < close and (toks[q] in CAST_WORDS or toks[q] in types) and q not in pending:
                pos[0] = close + 1
                return "R" if unary() == "R" else "U"     # a cast
            pos[0] = q
            v = comma()
            if pos[0] != close:
                raise _Bad
            pos[0] = close + 1
            return v
        pos[0] = p + 1
        if t == '""':
            return "U"
        if t[0].isdigit():
            v = _int(t)
            if v is None or "u" in t.lower() or not -2 ** 31 <= v < 2 ** 31:
                return "U"
            return v
        if t in SIZE_WORDS:
            unary()
            return "U"
        if t in enums or t.startswith(COUNTOF):
            return "U"
        if _is_ident(t) and t not in C_WORDS:
            return "R"
        raise _Bad

    def postfix():
        v = primary()
        while True:
            t = peek()
            if t in ("(", "[") and pos[0] in match and match[pos[0]] < b:
                pos[0] = match[pos[0]] + 1
            elif t in (".", "->") and pos[0] + 1 < b:
                pos[0] += 2
            elif t in ("++", "--"):
                pos[0] += 1
            else:
                return v
            v = "R"

    def unary():
        if pos[0] in pending:
            return postfix()
        t = peek()
        if t in ("!", "~", "-", "+"):
            pos[0] += 1
            v = unary()
            if not isinstance(v, int):
                return v
            r = {"!": int(v == 0), "~": ~v, "-": -v, "+": v}[t]
            return r if -2 ** 31 <= r < 2 ** 31 else "U"
        if t in ("*", "&", "++", "--"):
            pos[0] += 1
            unary()
            return "R"
        if t == "&&":                                     # &&label
            pos[0] += 2
            return "R"
        if t == "__extension__":
            pos[0] += 1
            return unary()
        return postfix()

    def binary(level):
        if level == len(BINARY_LEVELS):
            return unary()
        v = binary(level + 1)
        while peek() in BINARY_LEVELS[level] and pos[0] not in pending:
            op = toks[pos[0]]
            pos[0] += 1
            v = _apply(op, v, binary(level + 1))
        return v

    def ternary():
        c = binary(0)
        if peek() != "?":
            return c
        pos[0] += 1
        x = comma()
        if peek() != ":":
            raise _Bad
        pos[0] += 1
        y = assignment()
        if isinstance(c, int):
            return x if c else y
        if c == "U" or "U" in (x, y):
            return "U"
        return x if isinstance(x, int) and x == y else "R"

    def assignment():
        v = ternary()
        if peek() in ASSIGN_OPS:
            op = toks[pos[0]]
            pos[0] += 1
            r = assignment()
            return 0 if op == "=" and r == 0 else "U" if r == "U" else "R"
        return v

    def comma():
        v = assignment()
        while peek() == ",":
            pos[0] += 1
            v = assignment()
        return v

    try:
        v = comma()
        if pos[0] != b or pending:
            raise _Bad
        return v
    except (_Bad, RecursionError):
        return "R" if any(_is_ident(t) and t not in C_WORDS | SIZE_WORDS and t not in enums and not t.startswith(COUNTOF)
                          for t in toks[a:b]) else "U"


def _truth(v):
    """T (a nonzero constant), F (zero), U (a constant the tool cannot evaluate) or R (a runtime value)."""
    return ("T" if v else "F") if isinstance(v, int) else v


class _Reach:
    """Which tokens of a function body may execute (`live`: 1 per token index). A call or store counts only at a live index.

    Levels: 0 dead, 1 reachable only for some value of a constant the tool cannot evaluate, 2 reachable. Code is live only at
    level 2 outside every arm of such a constant (`world` 0). A label is live once a plain `goto` at a live place names it
    (iterated to a fixed point); a computed goto or `&&label` makes no label live."""

    def __init__(self, toks, match, holes, enums, noreturn, types):
        self.toks, self.match, self.holes, self.enums, self.noreturn, self.types = toks, match, holes, enums, noreturn, types
        n = len(toks)
        self.labels = set()
        while True:
            self.live, self.gotos, self.world, self.frames = bytearray(n), set(), 0, []
            self.seq(0, n, 2)
            if self.gotos <= self.labels:
                break
            self.labels |= self.gotos

    # --- conditions and expressions

    def cond(self, a, b):
        return _truth(_cval(self.toks, self.match, a, b, self.enums, self.holes, self.types))

    def clear(self, a, b):
        if a < b:
            self.live[a:b] = bytes(b - a)

    def expr(self, a, b, r):
        """Walk the expression toks[a:b] entered at level r: the level after it (lower when it can never complete)."""
        if r == 2 and self.world == 0 and a < b:
            self.live[a:b] = b"\x01" * (b - a)
        return self.prune(a, b, r)

    def _top(self, a, b):
        """The top-level token indices of toks[a:b] (groups skipped)."""
        toks, match, k = self.toks, self.match, a
        while k < b:
            yield k
            k = match[k] + 1 if toks[k] in OPEN and k in match and match[k] < b else k + 1

    def _parts(self, a, b, ops):
        cuts = [k for k in self._top(a, b) if self.toks[k] in ops]
        return [(lo, hi) for lo, hi in zip([a] + [c + 1 for c in cuts], cuts + [b])]

    def prune(self, a, b, r):
        """Clear the parts of the expression toks[a:b], entered at level r, that never run; the level after it.

        Evaluation that cannot complete (a no-return call in any evaluated position) lowers the level: what is sequenced after
        it runs at the lower level, and an operand evaluated in no fixed order beside it gets no credit (`settle`). On a runtime
        branch (`?:` arms, an `&&`/`||` right operand) the level after is the best one: the other path still completes."""
        toks, match = self.toks, self.match
        if a >= b:
            return r
        if r < 2 or self.world:
            self.clear(a, b)
        if r == 0:
            return 0
        cuts = _comma_cuts(toks, match, a, b)            # before `?:`: a comma in a `?:` middle operand is no cut
        if cuts:
            for lo, hi in zip([a] + [c + 1 for c in cuts], cuts + [b]):
                r = self.prune(lo, hi, r)
            return r
        top = list(self._top(a, b))
        asg = next((k for k in top if toks[k] in ASSIGN_OPS), None)
        q = next((k for k in top if toks[k] == "?"), None)
        if q is not None and (asg is None or q < asg):
            depth, colon = 0, None
            for k in top:
                if k <= q:
                    continue
                if toks[k] == "?":
                    depth += 1
                elif toks[k] == ":":
                    if depth == 0:
                        colon = k
                        break
                    depth -= 1
            if colon is not None:
                c = self.cond(a, q)
                out = self.prune(a, q, r)
                (m0, m1), (l0, l1) = (q + 1, colon), (colon + 1, b)
                if c == "T":
                    self.clear(l0, l1)
                    return self.prune(m0, m1, out)
                if c == "F":
                    self.clear(m0, m1)
                    return self.prune(l0, l1, out)
                world = int(c == "U")
                self.world += world
                try:
                    o1, o2 = self.prune(m0, m1, out), self.prune(l0, l1, out)
                finally:
                    self.world -= world
                return self.lohi(o1, o2) if world else max(o1, o2)
        if asg is not None:                               # the two sides in no fixed order
            return self.settle(a, b, [(a, asg, self.prune(a, asg, r)), (asg + 1, b, self.prune(asg + 1, b, r))], r)
        for op, stop in (("||", "T"), ("&&", "F")):
            parts = self._parts(a, b, {op})
            if op == "&&":                                # a unary `&&label` is no operator
                cuts = [k for k in top if toks[k] == "&&" and k > a and (_is_ident(toks[k - 1]) or toks[k - 1][0].isdigit()
                                                                       or toks[k - 1] in ('""', ")", "]", "++", "--"))]
                parts = [(lo, hi) for lo, hi in zip([a] + [c + 1 for c in cuts], cuts + [b])]
            if len(parts) > 1:
                lvl, exits = r, []
                for i, (lo, hi) in enumerate(parts):
                    c = self.cond(lo, hi)
                    out = self.prune(lo, hi, lvl)
                    if i == len(parts) - 1 or c == stop:  # the last operand, or a constant that stops the chain
                        exits.append(out)
                        self.clear(hi, b)
                        break
                    if c == "U":                          # the rest runs only for some value of the constant
                        self.clear(hi, b)
                        self.world += 1
                        try:
                            rest = self.prune(parts[i + 1][0], b, out)
                        finally:
                            self.world -= 1
                        exits.append(self.lohi(out, rest))
                        break
                    if c == "R":                          # the chain may stop here
                        exits.append(out)
                    lvl = out
                return max(exits)
        units, k = [], a
        while k < b:                                       # a leaf: its operands, and no unparenthesised sizeof operand
            t = toks[k]
            if t in SIZE_WORDS:
                end = self._operand_end(k + 1, b)
                self.clear(k + 1, end)
                k = end
            elif (t in OPEN and k in match and match[k] < b) or (_is_ident(t) and t not in C_WORDS):
                end, out = self._postfix(k, b, r)
                units.append((k, end, out))
                k = end
            else:
                k += 1
        return self.settle(a, b, units, r)

    def settle(self, a, b, items, r):
        """Operands toks[lo:hi] of toks[a:b] (items: (lo, hi, level after)), evaluated in no fixed order at level r. When one
        never completes, the others may never run: when unsure, no credit, so only that one keeps its marks (none do when two
        never complete). The level after them all."""
        low = [(lo, hi) for lo, hi, out in items if out < r]
        if len(low) == 1:
            self.clear(a, low[0][0])
            self.clear(low[0][1], b)
        elif low:
            self.clear(a, b)
        return min([r] + [out for _, _, out in items])

    def _postfix(self, k, b, r):
        """Walk the postfix expression at toks[k] (a primary, then `[]`, `()`, `.`, `->`, `++`, `--`) entered at level r:
        (the index past it, the level after it). A call happens only when its callee and arguments complete; a call that
        may reach a no-return function (`_no_return_callee`) never completes."""
        toks, match = self.toks, self.match
        start, comps, lvl = k, [], r
        named = _is_ident(toks[k])
        decl = named and _declares(toks, k)                # a declarator: `void f(void)` is no call
        if not named:
            close = match[k]
            if toks[k] == "(" and k + 1 < close and toks[k + 1] == "{" and k + 1 in match:
                self.clear(k + 1, close)                   # a statement expression: a block
                out = self.seq(k + 2, match[k + 1], r)
            elif toks[k] == "{":
                out = self._list(k + 1, close, r)
            else:
                out = self.prune(k + 1, close, r)
            comps.append((k, close + 1, out))
            k = close + 1
        else:
            k += 1
        plain = named and not decl
        while k < b:
            t = toks[k]
            if t in (".", "->"):
                k, plain = min(k + 2, b), False
            elif t in ("++", "--"):
                k += 1
            elif t == "[" and k in match and match[k] < b:
                close = match[k]
                comps.append((k, close + 1, self.prune(k + 1, close, lvl)))
                k, plain = close + 1, False
            elif t == "(" and k in match and match[k] < b:
                close = match[k]
                if decl:
                    comps.append((k, close + 1, self.prune(k + 1, close, lvl)))
                    k = close + 1
                    continue
                comps += [(lo, hi, self.prune(lo, hi, lvl)) for lo, hi in self._arg_spans(k + 1, close)]
                out = self.settle(start, close + 1, comps, lvl)
                if out == lvl and self._no_return_callee(start, k, plain):
                    out = 0
                comps, k, plain, lvl = [], close + 1, False, min(lvl, out)
            else:
                break
        return k, self.settle(start, k, comps, lvl) if comps else lvl

    def _no_return_callee(self, a, b, plain):
        """True when the callee toks[a:b] of a call may be a no-return function, so the call may never complete. A designator
        stripped of any redundant parentheses and unary `*`/`&` (`abort`, `(abort)`, `((abort))`, `(*abort)`, `(&abort)`) is
        one when what remains is a no-return name (a parenthesised declarator, `void (abort)(void)`, calls nothing). Any other
        callee expression (a member, a subscript, a cast, a call's result, a `?:`) that names a no-return function may be one:
        when unsure, no credit."""
        toks, match, noreturn = self.toks, self.match, self.noreturn
        if plain:
            return toks[a] in noreturn
        lo, hi = a, b
        while lo < hi:
            if toks[lo] in ("*", "&"):
                lo += 1
            elif toks[lo] == "(" and match.get(lo) == hi - 1:
                lo, hi = lo + 1, hi - 1
            else:
                break
        if hi - lo == 1 and _is_ident(toks[lo]):
            return toks[lo] in noreturn and not _declares(toks, a)
        return any(t in noreturn for t in toks[a:b])

    def _arg_spans(self, a, b):
        """The comma-separated operands of toks[a:b] (empty when there are none)."""
        if a >= b:
            return []
        cuts = _comma_cuts(self.toks, self.match, a, b)
        return list(zip([a] + [c + 1 for c in cuts], cuts + [b]))

    def _list(self, a, b, r):
        """A brace initialiser list toks[a:b]: its elements in no fixed order."""
        return self.settle(a, b, [(lo, hi, self.prune(lo, hi, r)) for lo, hi in self._arg_spans(a, b)], r)

    def _operand_end(self, k, b):
        """The index past the unary operand starting at toks[k]."""
        toks, match = self.toks, self.match
        while k < b and toks[k] in {"*", "&", "-", "+", "!", "~", "++", "--", "__extension__"} | SIZE_WORDS:
            k += 1
        if k < b and toks[k] in OPEN and k in match:
            k = match[k] + 1
        elif k < b:
            k += 1
        while k < b:
            if toks[k] in ("(", "[") and k in match:
                k = match[k] + 1
            elif toks[k] in (".", "->"):
                k += 2
            elif toks[k] in ("++", "--"):
                k += 1
            else:
                break
        return min(k, b)

    # --- statements

    def record(self, frame, key, lvl):
        if frame["world"] < self.world:
            lvl = min(lvl, 1)
        frame[key] = max(frame[key], lvl)

    @staticmethod
    def lohi(*levels):
        """The level after an arm of an unknown constant: reachable only when every outcome reaches it."""
        lo, hi = min(levels), max(levels)
        return lo if lo == 2 else min(hi, 1)

    def seq(self, s, e, r):
        k = s
        while k < e:
            k, r = self.stmt(k, e, r)
        return r

    def group(self, s, e):
        """The `( ... )` at toks[s] (its closer), or None."""
        return self.match[s] if s < e and self.toks[s] == "(" and s in self.match and self.match[s] < e else None

    def arm(self, s, e, r, world):
        self.world += world
        try:
            return self.stmt(s, e, r)
        finally:
            self.world -= world

    def stmt(self, s, e, r):
        """Walk the statement at toks[s] entered at level r: (index past it, the level after it)."""
        toks, match = self.toks, self.match
        t = toks[s]
        if t == "{" and s in match and match[s] < e:
            return match[s] + 1, self.seq(s + 1, match[s], r)
        if t in (";", "else"):                            # an empty statement, or a stray `else`
            return s + 1, r
        if t in ("case", "default"):
            k, depth = s + 1, 0
            while k < e and not (toks[k] == ":" and depth == 0):
                depth += toks[k] == "?"
                depth -= toks[k] == ":"
                k = match[k] + 1 if toks[k] in OPEN and k in match else k + 1
            sw = next((f for f in reversed(self.frames) if f["kind"] == "switch"), None)
            if sw is None:
                return k + 1, r
            sw["default"] |= t == "default"
            entry = sw["entry"] if sw["world"] == self.world else min(sw["entry"], 1)
            return k + 1, max(r, entry)
        if _is_ident(t) and t not in C_WORDS and s + 1 < e and toks[s + 1] == ":":
            return s + 2, max(r, 2 if t in self.labels else 0)
        close = self.group(s + 1, e) if t in ("if", "while", "for", "switch") else None
        if t == "if" and close is not None:
            c = self.cond(s + 2, close)
            out = self.expr(s + 2, close, r)
            world = int(c == "U")
            k, ta = self.arm(close + 1, e, 0 if c == "F" else out, world)
            ea = 0 if c == "T" else out
            if k < e and toks[k] == "else":
                k, ea = self.arm(k + 1, e, ea, world)
            return k, (self.lohi(ta, ea) if world else max(ta, ea))
        if t == "while" and close is not None:
            c = self.cond(s + 2, close)
            cout = self.expr(s + 2, close, r)
            frame = self.loop()
            k, ba = self.arm(close + 1, e, 0 if c == "F" else cout, int(c == "U"))
            self.frames.pop()
            lvl = max(r, ba, frame["cont"])
            cl = self.expr(s + 2, close, lvl)
            after = self.after_loop(c, r, frame, ba)
            return k, (min(after, max(cl, frame["brk"])) if cl < lvl else after)
        if t == "for" and close is not None:
            semis = [k for k in self._top(s + 2, close) if toks[k] == ";"]
            if len(semis) == 2:
                (i0, i1), (c0, c1), (p0, p1) = (s + 2, semis[0]), (semis[0] + 1, semis[1]), (semis[1] + 1, close)
                r = self.expr(i0, i1, r)
                c = self.cond(c0, c1) if c0 < c1 else "T"
                cout = self.expr(c0, c1, r) if c0 < c1 else r
                frame = self.loop()
                world = int(c == "U")
                k, ba = self.arm(close + 1, e, 0 if c == "F" else cout, world)
                self.frames.pop()
                self.world += world
                try:
                    pl = self.expr(p0, p1, max(ba, frame["cont"]))
                finally:
                    self.world -= world
                lvl = max(r, pl)
                cl = self.expr(c0, c1, lvl) if c0 < c1 else lvl
                after = self.after_loop(c, r, frame, ba)
                return k, (min(after, max(cl, frame["brk"])) if cl < lvl else after)
        if t == "do":
            frame = self.loop(self.world)
            k, ba = self.stmt(s + 1, e, r)
            self.frames.pop()
            if k < e and toks[k] == "while":
                close = self.group(k + 1, e)
                if close is not None:
                    c = self.cond(k + 2, close)
                    cl = self.expr(k + 2, close, max(ba, frame["cont"]))
                    k = close + 1 + (close + 1 < e and toks[close + 1] == ";")
                    out = {"T": frame["brk"], "U": self.lohi(frame["brk"], max(cl, frame["brk"]))}
                    return k, out.get(c, max(cl, frame["brk"]))
            return k, max(ba, frame["brk"])
        if t == "switch" and close is not None:
            c = self.cond(s + 2, close)
            out = self.expr(s + 2, close, r)
            frame = {"kind": "switch", "brk": 0, "default": False, "world": self.world, "entry": out if c == "R" else min(out, 1)}
            self.frames.append(frame)
            k, ba = self.stmt(close + 1, e, 0)
            self.frames.pop()
            return k, max(frame["brk"], ba, 0 if frame["default"] else frame["entry"])
        end = _to_semi(toks, match, s, e)
        stop = end - 1 if end > s and toks[end - 1] == ";" else end
        if t in ("break", "continue"):
            f = next((f for f in reversed(self.frames) if t == "break" or f["kind"] == "loop"), None)
            if f is not None:
                self.record(f, "brk" if t == "break" else "cont", r)
            return end, 0
        if t == "goto":
            if s + 1 < e and _is_ident(toks[s + 1]) and r == 2 and self.world == 0:
                self.gotos.add(toks[s + 1])
            self.expr(s + 1, stop, r)
            return end, 0
        out = self.expr(s + 1 if t == "return" else s, stop, r)
        return end, (0 if t == "return" else out)

    def loop(self, world=None):
        frame = {"kind": "loop", "brk": 0, "cont": 0, "world": self.world if world is None else world}
        self.frames.append(frame)
        return frame

    def after_loop(self, c, r, frame, ba):
        if c == "T":
            return frame["brk"]
        if c == "U":
            return self.lohi(r, frame["brk"])
        return max(r, frame["brk"], ba, frame["cont"]) if c == "R" else max(r, ba, frame["cont"])


def _params(header):
    """The parameter names of a function definition's header (its last parenthesised group)."""
    h = header.rstrip()
    while True:                                   # drop trailing attributes / asm labels
        m = re.search(r"\b(?:__attribute__|__asm__|asm)\s*\(", h)
        if not m or h[_skip_group(h, m.end() - 1, "(", ")"):].strip():
            break
        h = h[:m.start()].rstrip()
    if not h.endswith(")"):
        return []
    depth = 0
    for j in range(len(h) - 1, -1, -1):
        depth += h[j] == ")"
        depth -= h[j] == "("
        if depth == 0:
            toks = TOKEN_RE.findall(h[j + 1:-1])
            names = [_decl_name(" ".join(p)) for p in _split(toks, _matches(toks), 0, len(toks))]
            return [n if n and n not in C_WORDS else None for n in names]
    return []


Store = collections.namedtuple("Store", "base decl arr sidx member complex rhs lhs")
Store.__doc__ = """One store in a function body: to `base` (declared there when `decl`; `arr` an array declarator), at index set `sidx`
(None for none, empty for an unproven index) and member `member`; `complex` for a compound or stepping store, a store through a
pointer or a longer chain (it leaves the value unknown); `rhs` the tokens stored, `lhs` those of the left side."""


def _lhs(toks, match, i):
    """The tokens of the left side of the store whose operator is toks[i]."""
    s = i - 1
    while s >= 0:
        t = toks[s]
        if t in (")", "]") and s in match:
            s = match[s] - 1
            continue
        if t in (";", "{", "}", ",", "=", "(", "["):
            break
        s -= 1
    return toks[s + 1:i]


def _lvalue(lhs):
    """(base, declared, array declarator, index set or None, member or None, complex) of a store's left side, else None."""
    lm = _matches(lhs)
    for k in range(len(lhs) - 2):                 # a `(*name)` or `(*name[N])` declarator, or a store through `(*name)`
        if lhs[k] == "(" and lhs[k + 1] == "*":
            m = k + 1
            while m < len(lhs) and lhs[m] in ("*", "const", "volatile"):
                m += 1
            e = m + 1
            while e < len(lhs) and lhs[e] == "[" and e in lm:
                e = lm[e] + 1
            if e < len(lhs) and _is_ident(lhs[m]) and lhs[e] == ")":
                typed = any(_is_ident(t) and t not in DECL_OK_BEFORE for t in lhs[:k])
                return lhs[m], typed, e > m + 1, None, None, not typed
    for b in range(len(lhs) - 1, -1, -1):
        t = lhs[b]
        if not (_is_ident(t) and t not in C_WORDS and (b == 0 or lhs[b - 1] not in (".", "->"))):
            continue
        if _chain(lhs, lm, b + 1)[-1] != len(lhs):
            continue
        j, sidx, member = b + 1, None, None
        if j < len(lhs) and lhs[j] == "[" and j in lm:
            sidx, j = _index(lhs[j + 1:lm[j]]), lm[j] + 1
        if j + 1 < len(lhs) and lhs[j] in (".", "->"):
            member, j = lhs[j + 1], j + 2
        pre = list(lhs[:b])
        while pre and pre[0] in DECL_OK_BEFORE:
            pre.pop(0)
        if not pre:
            return t, False, False, sidx, member, j != len(lhs)
        if all(_is_ident(x) or x == "*" for x in pre) and any(_is_ident(x) for x in pre):
            return t, True, sidx is not None, None, None, j != len(lhs) or member is not None
        return t, False, False, sidx, member, True     # a store through a pointer or a cast
    return None


def _relevant(s, idx, field):
    """Can store `s` set the value a read at index set `idx`, member `field` finds?"""
    if s.complex:
        return True
    if s.member and field and s.member != field:
        return False
    return not (s.sidx and idx and not s.sidx & idx)


def _target_names(toks):
    """Every name tokens `toks` mention (no member after `.` or `->`, no keyword or scalar type): the names an unrecognised store
    or operand may write, over-approximated."""
    return {t for k, t in enumerate(toks) if _is_ident(t) and t not in C_WORDS and t not in SCALAR_TYPES
            and not (k and toks[k - 1] in (".", "->"))}


def _operand(toks, match, k):
    """The names the unary operand at toks[k] (`&`, `++`, `--`) may designate: past any `*`, a name, or every name in a
    parenthesised group."""
    while k < len(toks) and toks[k] == "*":
        k += 1
    if k < len(toks) and toks[k] == "(" and k in match:
        return _target_names(toks[k + 1:match[k]])
    if k < len(toks) and _is_ident(toks[k]) and toks[k] not in C_WORDS:
        return {toks[k]}
    return set()


def _strip_bodies(text):
    """`text` without its brace groups (struct and union bodies)."""
    while (t := re.sub(r"\{[^{}]*\}", " ", text)) != text:
        text = t
    return text


def _const_object(decl, name):
    """True when declaration tokens `decl` (the text before any initialiser) make object `name` itself const: a `const` after the
    last `*` before the name, or a `const` and no `*` at all (a const struct, array or typedef'd pointer)."""
    decl = list(decl)
    if name not in decl:
        return False
    pre = decl[:len(decl) - 1 - decl[::-1].index(name)]
    stars = [k for k, t in enumerate(pre) if t == "*"]
    return "const" in (pre[stars[-1] + 1:] if stars else pre)


class _Body:
    """The calls and stores of one function body: calls [(base, index tokens, member, args, loops, unconditional)] (loops: the
    proven `for` loops round the call, innermost first, as (variable, lo, hi)), stores [Store], and `written`, the names stored to,
    stepped or address-taken. The names the resolver must not trust: `tainted`, the names an unrecognised store, step or `&` may
    write (`events`: (token index, name) of each); `passed`, the names passed bare (decayed, or by value) to a call; `bare`, the
    names read as a whole value (copied, compared, returned), which aliases a table or record."""

    def __init__(self, text, header, count=None, types=frozenset(), enums=frozenset(), noreturn=frozenset()):
        holes = []
        stripped = strip_unevaluated(_countof(text), keep_members=True, holes=holes)
        starts = [m.start() for m in TOKEN_RE.finditer(stripped)]
        toks = TOKEN_RE.findall(stripped)
        match = _matches(toks)
        types = frozenset(types) | _typedef_names(toks, match)
        holes = [(bisect.bisect_left(starts, at), names) for at, names in holes]   # (index of the token after it, names)
        live = _Reach(toks, match, holes, frozenset(enums) | _enumerators(toks, match), frozenset(noreturn) | NORETURN, types).live
        self.params = _params(header)
        self.calls, self.stores = [], []
        self.tainted, self.events, self.passed, self.bare = set(), [], set(), set()
        n = len(toks)
        self.written = {t for i, t in enumerate(toks) if _is_ident(t) and ((i + 1 < n and toks[i + 1] in ASSIGN_OPS | {"++", "--"})
                                                                           or (i and toks[i - 1] in ("++", "--", "&")))}

        pending = []

        def call(i, base, idx, field, args):
            pending.append((i, base, idx, field, args))

        for i, t in enumerate(toks):
            if _is_ident(t) and t not in C_WORDS and (i == 0 or toks[i - 1] not in (".", "->")):
                idx, field, j = _chain(toks, match, i + 1)
                if j < n and toks[j] == "(" and j in match and not _declares(toks, i):
                    call(i, t, idx, field, _split(toks, match, j + 1, match[j]))
            elif t == "(" and i in match:             # (*base...)(args)
                k = i + 1
                while k < n and toks[k] == "*":
                    k += 1
                if k < n and _is_ident(toks[k]) and toks[k] not in C_WORDS:
                    idx, field, j = _chain(toks, match, k + 1)
                    close = match[i]
                    if j == close and close + 1 < n and toks[close + 1] == "(" and close + 1 in match and not _declares(toks, i):
                        call(i, toks[k], idx, field, _split(toks, match, close + 2, match[close + 1]))
            if t in ASSIGN_OPS:
                self._store(toks, match, i, t != "=" or not live[i])   # a store in dead code: not trusted
            elif t in ("++", "--"):
                if i and (_is_ident(toks[i - 1]) or toks[i - 1] in (")", "]")):
                    self._store(toks, match, i, True)
                k = i + 1
                while k < n and toks[k] == "(":
                    k += 1
                if k < n and _is_ident(toks[k]) and toks[k] not in C_WORDS:
                    self.stores.append(Store(toks[k], False, False, None, None, True, (), ()))
                self._taint(i, _operand(toks, match, i + 1))   # `++p`, `++(*p)`, and the `++p` after `if (n)`
            elif t == "&":                                   # an address taken (`&p`, `&t[1]`; a bitwise `&` over-taints)
                self._taint(i, _operand(toks, match, i + 1))
            if _is_ident(t) and t not in C_WORDS and t not in SCALAR_TYPES and not (i and toks[i - 1] in (".", "->")) \
                    and not (i + 1 < n and toks[i + 1] in ASSIGN_OPS | {"[", ".", "->", "(", "++", "--"}) and not _declares(toks, i):
                self.bare.add(t)
        for _, _, _, _, args in pending:
            for a in args:
                self.passed |= {t for k, t in enumerate(a) if _is_ident(t) and t not in C_WORDS and t not in SCALAR_TYPES
                                and not (k and a[k - 1] in (".", "->"))
                                and not (k + 1 < len(a) and a[k + 1] in ("[", ".", "->", "("))}
        amp = {w for m, w in self.events if toks[m] == "&"}
        events = self.events

        def touched(v, a, b):
            """May toks[a:b], or an alias anywhere, write loop variable v in a form not recognised, or toks[a:b] name or rebind v
            other than in plain expressions (`_plain_uses`; an unevaluated operand that names v, or any typeof, counts)?"""
            return (v in amp or any(a <= m < b and w == v for m, w in events)
                    or any(a <= k < b and (v in names or names & TYPEOF_WORDS) for k, names in holes)
                    or not _plain_uses(toks, match, a, b, v, types))

        def elements(name):                        # the element count of array `name`, when proven (`_elements`)
            if name in self.params:
                return None
            sts = [st for st in self.stores if st.base == name]
            if sts:
                st = sts[0]
                return _elements(st.lhs, st.rhs) if len(sts) == 1 and st.decl and st.arr and st.rhs[:1] == ("{",) else None
            return count(name) if count else None

        loops = []
        _stmts(toks, match, 0, n, loops, elements, touched, [{}])
        for i, base, idx, field, args in pending:
            if not live[i]:                        # a call in code that never runs (`_Reach`) is not recorded
                continue
            env = tuple(lp for lp, spans in loops if any(a <= i < b for a, b in spans))
            self.calls.append((base, idx, field, args, env, _unconditional(toks, i)))

    def _taint(self, i, names):
        for v in names:
            self.tainted.add(v)
            self.events.append((i, v))

    def _store(self, toks, match, i, complex_):
        lv = _lvalue(_lhs(toks, match, i))
        if lv is None:                             # `(p) = f`, `*(&p) = f`: a store not recognised taints every name it mentions
            self._taint(i, _target_names(_lhs(toks, match, i)))
            return
        rhs = ()
        if toks[i] == "=":
            j, n = i + 1, len(toks)
            if j < n and toks[j] == "{" and j in match:
                rhs = toks[j:match[j] + 1]
            else:
                while j < n and toks[j] not in (";", ",") and toks[j] not in CLOSE:
                    j = match[j] + 1 if toks[j] in OPEN and j in match else j + 1
                rhs = toks[i + 1:j]
        base, decl, arr, sidx, member, cx = lv
        self.stores.append(Store(base, decl, arr, sidx, member, cx or complex_, tuple(rhs), tuple(_lhs(toks, match, i))))


class Walk:
    """What the registered entry points run: every fixture function they reach through calls (direct, or through a function pointer
    that flows from a function name, a table entry, an argument or an assignment), and the names out of the fixtures that reached code
    calls (`refs`: {path: {name: via}}, via "" for a call through a plain name or pointer, else the table that held it)."""

    def __init__(self, tus, heads, decls, entries, types=None, known=None):
        self.tus, self.heads, self.decls, self.types = tus, heads, decls, types or {}
        self.known = known or {}                   # {path: (enumerator names, no-return function names)}
        self.exported = collections.defaultdict(list)
        for path, defs in tus.items():
            for name, (static, _) in defs.items():
                if not static:
                    self.exported[name].append(path)
        self.bodies = {}
        self.reached = {(self.exported[e][0], e) for e in entries if len(self.exported.get(e, ())) == 1
                        and any(k == "function" for k, _ in tus[self.exported[e][0]][e][1])}
        self.sites = collections.defaultdict(set)
        self.refs = {path: {} for path in tus}
        self._gstores = None
        self._gtaint = None

    def body(self, path, name):
        key = (path, name)
        if key not in self.bodies:
            texts = [t for k, t in self.tus[path][name][1] if k == "function"]
            enums, noreturn = self.known.get(path, (frozenset(), frozenset()))
            self.bodies[key] = _Body(texts[-1], self.heads[path].get(name, ""), lambda x: self._count(path, x),
                                     self.types.get(path, frozenset()), enums, noreturn)
            b = self.bodies[key]
            local = set(b.params) | {st.base for st in b.stores if st.decl or self._file_scope(path, st.base) is None}
            b.local = local
            b.lstores = collections.defaultdict(list)     # stores to a parameter or local, by name
            b.gstores = []                                # stores to a file-scope name
            for st in b.stores:
                (b.lstores[st.base] if st.base in local else b.gstores).append(st)
        return self.bodies[key]

    def gstores(self):
        """{global-alias key: [(path, function, Store)]}: the stores to each file-scope name in every fixture function (reached or
        not, so the count of a name's sources never changes during the walk)."""
        if self._gstores is None:
            self._gstores = collections.defaultdict(list)
            for path, defs in sorted(self.tus.items()):
                for name, (_, entries) in sorted(defs.items()):
                    if any(k == "function" for k, _ in entries):
                        for st in self.body(path, name).gstores:
                            self._gstores[self._file_scope(path, st.base)].append((path, name, st))
        return self._gstores

    def gtaint(self):
        """({global-alias key}, {global-alias key}): the file-scope names some fixture function (reached or not) or file-scope
        initialiser may write in a form the resolver does not recognise (an unrecognised store or step, `&name`, the name passed to
        a call), and the names read whole (copied, compared, passed on), which may alias a table or record."""
        if self._gtaint is None:
            hard, alias = set(), set()
            for path, defs in sorted(self.tus.items()):
                for name, (_, entries) in sorted(defs.items()):
                    if any(k == "function" for k, _ in entries):
                        b = self.body(path, name)
                        for names, out in ((b.tainted | b.passed, hard), (b.bare, alias)):
                            out |= {self._file_scope(path, v) for v in names - b.local} - {None}
                    for k, text in entries:
                        if k == "function":
                            continue
                        toks = TOKEN_RE.findall(strip_unevaluated(text, keep_members=True))
                        for m, t in enumerate(toks):
                            if t == "&":
                                hard |= {self._file_scope(path, v) for v in _operand(toks, _matches(toks), m + 1)} - {None}
                            elif _is_ident(t) and t not in C_WORDS and not (m and toks[m - 1] in (".", "->")) \
                                    and not (m + 1 < len(toks) and toks[m + 1] in ("[", ".", "->", "(")):
                                alias.add(self._file_scope(path, t))
            self._gtaint = (hard, alias - {None})
        return self._gtaint

    def _count(self, path, name):
        """The element count of file-scope array `name` seen from `path` (`_elements`): one definition with an initialiser, else
        None."""
        defs = self.tus[path].get(name, (None, []))[1]
        head = self.heads[path].get(name, "")
        if len(defs) != 1 or defs[0][0] != "object" or not _is_array(head):
            return None
        h = head
        while (h2 := re.sub(r"\{[^{}]*\}", " ", h)) != h:
            h = h2
        return _elements(TOKEN_RE.findall(strip_unevaluated(h)), TOKEN_RE.findall(strip_unevaluated(defs[0][1], keep_members=True)))

    def _file_scope(self, path, name):
        """The global-alias key of file-scope name `name` seen from `path`, else None."""
        if name in self.tus[path]:
            return (path, name) if self.tus[path][name][0] else ("", name)
        if name in self.decls[path]:
            return (path, name) if self.decls[path][name] else ("", name)
        return None

    def run(self):
        changed = True
        while changed:
            changed = False
            for path, name in sorted(self.reached):
                b = self.body(path, name)
                for base, itoks, field, args, env, uncond in b.calls:
                    idx = None if itoks is None else self.index(path, name, itoks, env, uncond, set())
                    for atom in self.resolve(path, name, base, idx, "", field, {}):
                        if atom[0] == "fn":
                            tgt = atom[1:]
                            site = (path, name, tuple(args), env, uncond)
                            if tgt not in self.reached:
                                self.reached.add(tgt)
                                changed = True
                            if site not in self.sites[tgt]:
                                self.sites[tgt].add(site)
                                changed = True
                        else:
                            _, rpath, rname, via = atom
                            old = self.refs[rpath].get(rname)
                            if old != "" and (old is None or via == ""):
                                self.refs[rpath][rname] = via
                                changed = True
        return self.refs

    def index(self, path, func, toks, env, uncond, guard):
        """The values index `toks` (in function `func` of `path`) provably takes: an integer literal; the variable of a proven loop
        round the read (`env`); or a parameter never written in its body and read unconditionally, at the values its call sites
        pass. Anything else: the empty set (no table entry gets credit)."""
        toks = tuple(toks)
        if len(toks) != 1:
            return frozenset()
        if _int(toks[0]) is not None:
            return _index(toks)
        for v, lo, hi in env:
            if v == toks[0]:
                return frozenset(range(lo, hi))
        b = self.body(path, func)
        if not uncond or toks[0] not in b.params or toks[0] in b.written or (path, func) in guard:
            return frozenset()
        k, out = b.params.index(toks[0]), set()
        for cpath, cfunc, args, cenv, cuncond in sorted(self.sites[(path, func)]):
            if k < len(args):
                out |= self.index(cpath, cfunc, args[k], cenv, cuncond, guard | {(path, func)})
        return frozenset(out)

    def resolve(self, path, func, name, idx, via, field, seen):
        """The atoms name `name` (read in function `func` of `path`, or at file scope with func None) may stand for: ("fn", path,
        function) or ("ref", path, name, via)."""
        key = (path, func, name)
        visits = seen.setdefault(key, set())
        if (idx, via, field) in visits or len(visits) >= MAX_VISITS:
            return []
        visits.add((idx, via, field))
        if idx is not None and not idx:
            return []                              # an index nothing is proven for credits no entry
        if field == DEEP:
            return []                              # a nested member or index: no credit
        whole = idx is not None or field is not None    # a table entry or a record member, which an alias may change
        if func is not None:
            b = self.body(path, func)
            if (name in b.params or name in b.lstores) and (name in b.tainted | b.passed or whole and name in b.bare) \
                    and not any(st.decl and _const_object(st.lhs, name) for st in b.lstores.get(name, ())):
                return []                              # a local written, passed or aliased in a form not recognised
            stores = [st for st in b.lstores.get(name, ()) if _relevant(st, idx, field)]
            if name in b.params:                       # a parameter: the values its call sites pass, unless the body stores to it
                if stores:
                    return []
                k, out = b.params.index(name), []
                for cpath, cfunc, args, _, _ in sorted(self.sites[(path, func)]):
                    if k < len(args):
                        out += self.values(cpath, cfunc, args[k], idx, via, field, False, seen)
                return out
            if name in b.lstores:                      # a local: its one store that can set the value read, else nothing
                return self._store(path, func, stores[0], idx, via, field, seen) if len(stores) == 1 else []
        gkey = self._file_scope(path, name)
        if gkey is None and len(self.exported.get(name, ())) == 1:
            gkey = ("", name)
        stores = [a for a in self.gstores().get(gkey, ()) if _relevant(a[2], idx, field)] if gkey else []
        if name in self.tus[path]:
            tpath = path
        elif len(self.exported.get(name, ())) == 1:
            tpath = self.exported[name][0]
        elif self.exported.get(name):
            return []                                  # several external definitions: no single one
        else:
            tpath = None
        defs = self.tus[tpath][name][1] if tpath else []
        if any(k == "function" for k, _ in defs):
            return [] if field else [("fn", tpath, name)]
        hard, alias = self.gtaint()
        if gkey is not None and (gkey in hard or whole and gkey in alias) and not (tpath and _const_object(
                TOKEN_RE.findall(_strip_bodies(strip_unevaluated(self.heads[tpath].get(name, "")))), name)):
            return []                                  # a global written, passed or aliased in a form not recognised
        inits = [text for k, text in defs if k != "function"]
        if len(inits) + len(stores) > 1:
            return []                                  # a global with more than one source (initialiser or store): no credit
        if inits:
            toks = tuple(TOKEN_RE.findall(strip_unevaluated(inits[0], keep_members=True)))
            return self.values(tpath, None, toks, idx, via or name, field, _is_array(self.heads[tpath].get(name, "")), seen)
        if stores:
            apath, afunc, st = stores[0]
            return self._store(apath, afunc, st, idx, via, field, seen) if (apath, afunc) in self.reached else []
        return [("ref", path, name, via)]

    def _store(self, path, func, st, idx, via, field, seen):
        """The atoms store `st` (in function `func` of `path`) gives a read at index set `idx`, member `field`."""
        if st.complex:
            return []
        if st.sidx is not None:                        # `t[N] = x`: only for a read whose index is proven to include N
            if not idx or not idx & st.sidx:
                return []
            idx = None
        if st.member is not None:                      # `r.m = x`: only for a read of member m
            if field != st.member:
                return []
            return self.values(path, func, st.rhs, idx, via, None, False, seen)
        return self.values(path, func, st.rhs, idx, via, field, st.arr, seen)

    def values(self, path, func, toks, idx, via, field, is_array, seen):
        """The atoms an initialiser or expression `toks` may evaluate to (a function name, a table, an element or an address of
        one, through casts, either arm of a conditional); any other expression (a call result, arithmetic) counts for nothing."""
        toks = list(toks)
        match = _matches(toks)
        while toks and toks[0] == "(" and match.get(0) == len(toks) - 1:
            toks = toks[1:-1]
            match = _matches(toks)
        if not toks:
            return []
        if toks[0] == "{" and match.get(0) == len(toks) - 1:
            out, pos, held = [], 0, set()
            for el in _split(toks, match, 1, len(toks) - 1):
                el, name = list(el), None
                if el[:1] == ["["] and "=" in el and el.index("=") == el.index("]") + 1:
                    pos = _int(el[1]) if el.index("]") == 2 else None
                    el = el[el.index("=") + 1:]
                elif len(el) > 2 and el[0] == "." and el[2] == "=":
                    name, el = el[1], el[3:]
                held.add(pos)
                if is_array:                       # an array element only for an index proven to select it
                    if idx is not None and pos in idx:
                        out += self.values(path, func, el, None, via, field, False, seen)
                elif not field:
                    out += self.values(path, func, el, idx, via, None, False, seen)
                elif name == field:                # a member read: only its designated element (`.m = x`), never a positional one
                    out += self.values(path, func, el, idx, via, None, False, seen)
                pos = None if pos is None else pos + 1
            if is_array and (idx is None or not idx <= held):
                return []                          # an index that may select an entry no initialiser holds: no credit
            return out
        arms = _arms(toks, match)
        if arms:                                  # `c ? x : y` flows x and y
            return [a for arm in arms for a in self.values(path, func, arm, idx, via, field, is_array, seen)]
        while toks[0] == "(" and 0 in match and match[0] + 1 < len(toks) and _is_cast(toks[1:match[0]]) \
                and (_is_ident(toks[match[0] + 1]) or toks[match[0] + 1] in ("(", "&", "*")):
            if idx is not None or field is not None:
                return []                          # an entry or member read through a cast: its layout is not proven
            toks = toks[match[0] + 1:]
            match = _matches(toks)
            while toks and toks[0] == "(" and match.get(0) == len(toks) - 1:
                toks = toks[1:-1]
                match = _matches(toks)
        while toks and toks[0] in ("&", "*"):
            toks = toks[1:]
        if not toks or not _is_ident(toks[0]) or toks[0] in C_WORDS:
            return []
        match = _matches(toks)
        ritoks, rfield, j = _chain(toks, match, 1)
        if rfield is not None:                     # `x = r.m`: a read of member m of r (a member of that member: no credit)
            if field is not None:
                return []
            field = rfield
        ridx = None if ritoks is None else _index(ritoks)
        if j == len(toks) - 2 and toks[j] == "+" and ridx is None:
            ridx, j = _index([toks[j + 1]]), j + 2
        if j != len(toks):
            return []
        return self.resolve(path, func, toks[0], _combine(ridx, idx), via, field, seen)


def _arms(toks, match):
    """The two value arms of a top-level conditional `c ? x : y` in toks, else None."""
    q, depth, i = None, 0, 0
    while i < len(toks):
        t = toks[i]
        if t in OPEN and i in match:
            i = match[i] + 1
            continue
        if t == "?":
            if q is None:
                q = i
            depth += 1
        elif t == ":" and q is not None:
            depth -= 1
            if depth == 0:
                return [toks[q + 1:i], toks[i + 1:]]
        i += 1
    return None


def _is_cast(toks):
    return bool(toks) and all(_is_ident(t) or t in ("*", "(", ")", "[", "]", ",", "...") or t[:1].isdigit() for t in toks)


def _is_array(header):
    """True when an object declarator declares an array (a `[` outside any struct body)."""
    h = header
    while True:
        h2 = re.sub(r"\{[^{}]*\}", " ", h)
        if h2 == h:
            return "[" in h
        h = h2


def reached_refs(tus, entries, heads=None, decls=None, types=None, known=None):
    """{path: {name: via}} for the names out of the fixtures that code reached from `entries` calls (`Walk`), from `tus` ({path:
    file_scope defs}), `heads` ({path: {name: header}}), `decls` ({path: {name: static}}, file-scope declarations with no
    initialiser), `types` ({path: the names its typedefs may declare}) and `known` ({path: (its enumerators, the functions it
    declares no-return)})."""
    return Walk(tus, heads or {p: {} for p in tus}, decls or {p: {} for p in tus}, entries, types, known).run()


def load_fixtures(root, jobs=None, flags=None, cc="gcc", registrations=None):
    """{relative path: {name: via}} (`reached_refs`) for every fixture translation unit (src/pc/functest/*.c but the runner and
    the wraps), preprocessed with the functest build's flags and walked from the entry points of the runner's active registrations
    (`runner_registrations`)."""
    root = Path(root)
    d = root / FUNCTEST_DIR
    paths = [f"{FUNCTEST_DIR}/{p.name}" for p in sorted(d.glob("*.c")) if p.name not in NOT_FIXTURES]
    if registrations is None:
        registrations = runner_registrations(root, flags, cc)
    jobs = jobs or min(16, os.cpu_count() or 4)

    def scan(rel):
        heads, decls = {}, {}
        code = STRING_RE.sub('""', project_text(fixture_preprocess(root, rel, flags, cc)))
        toks = TOKEN_RE.findall(strip_unevaluated(code, keep_members=True))
        m = _matches(toks)
        return (file_scope(code, heads, decls), heads, decls, _typedef_names(toks, m),
                (frozenset(_enumerators(toks, m)), frozenset(_noreturn_names(toks, m))))

    with concurrent.futures.ThreadPoolExecutor(jobs) as pool:
        got = dict(zip(paths, pool.map(scan, paths)))
    return reached_refs({p: g[0] for p, g in got.items()}, set(registrations.values()),
                        {p: g[1] for p, g in got.items()}, {p: g[2] for p, g in got.items()}, {p: g[3] for p, g in got.items()},
                        {p: g[4] for p, g in got.items()})


def registry_targets(names, links):
    """{(unit, function): registry name} from registry names: `<unit>_name` (longest unit first), `main_name` or a bare name (main);
    a `_dbl` suffix is dropped. A name may stand for several readings: all are kept (one that names no function is harmless)."""
    out = {}
    order = sorted(links, key=len, reverse=True)
    for reg in names:
        base = reg[:-4] if reg.endswith("_dbl") else reg
        out.setdefault(("main", base), reg)
        for link in order:
            if base.startswith(link + "_") and len(base) > len(link) + 1:
                out.setdefault((link, base[len(link) + 1:]), reg)
                break
    return out


def pc_symbol(unit, name):
    return name if unit == "main" else f"{unit}__{name}"


def replaced_symbols():
    """(PC symbols the functional-test build wraps or replaces by a double, FUNCTEST_REAL_ALIAS), from tools/pc/configure_pc.py."""
    import configure_pc as c
    syms = set()
    for lst in (c.FUNCTEST_FIXED_WRAPS, c.FUNCTEST_GEN_WRAPS, c.FUNCTEST_HIT_WRAPS, c.FUNCTEST_FX_WRAPS):
        syms.update(lst)
    syms.update(entry[1] for entry in c.FUNCTEST_DOUBLES)
    for ovl, names in c.FUNCTEST_OVL_DOUBLES:
        syms.update(pc_symbol(ovl, n) for n in names)
    return syms, dict(c.FUNCTEST_REAL_ALIAS)


# --- the functions of a unit ---------------------------------------------------------------------

def def_line(root, files, name, fallback_file):
    """`path:line` of the column-0 definition of `name` in `files`, else of its INCLUDE_ASM line, else the file alone."""
    head = re.compile(r"^[A-Za-z_][^;{}=\n]*\b" + re.escape(name) + r"\s*\([^;{]*(?:\{|$)")
    asm = re.compile(r"^\s*INCLUDE_ASM\([^)]*\b" + re.escape(name) + r"\s*\)")
    found_asm = None
    for f in files:
        try:
            lines = (Path(root) / f).read_text(errors="replace").split("\n")
        except OSError:
            continue
        for n, line in enumerate(lines, 1):
            if head.match(line):
                return f"{f}:{n}"
            if found_asm is None and asm.match(line):
                found_asm = f"{f}:{n}"
    return found_asm or fallback_file


def is_static(header, name):
    """Is `static` the storage class of the definition whose header is `header`?"""
    m = re.search(r"\b" + re.escape(name) + r"\s*\(", header)
    return STATIC_RE.search(progress.specifiers(header, m.start() if m else len(header))) is not None


def unit_cpp_flags(unit_name, source, version="us", code_only=None):
    """progress.unit_cpp_flags, except in a code-only checkout (`MML_CODE_ONLY`, a verified snapshot: tools/mjs/code_entry.py and
    portable_code_entry.py set it) for a link unit whose splat link script is absent there: LOGO, never in a snapshot (its data
    holds pictures). configure.unit_compiler checks the unit's `files:` overrides against the C files of that generated
    script (compiler_sources), which `make hygiene` would then need from LOGO's split. Here the same check reads the C files
    the unit's tracked splat yaml names (configure.splat_c_sources, what the next split links), and the flags are
    unit_compiler's merge (default, unit, the file's override) through configure.cpp_flags. Tracked configs only, no build
    output, no disc data (m7-homeshrink1). The full override validation still runs in every home `make check` (configure)."""
    cfg = progress.configure
    code_only = bool(os.environ.get("MML_CODE_ONLY")) if code_only is None else code_only
    units = cfg.load_units(version)
    link = unit_name.split("/")[0]
    if not code_only or link not in units:
        return progress.unit_cpp_flags(unit_name, source, version)
    compiler = units[link]["compiler"]
    own, missing = set(), False
    for u in units.values():
        if u["compiler"] != compiler:
            continue
        _, base, opts = cfg.splat_inputs(u["splat"])
        _, ld_path, _ = cfg.splat_outputs(base, opts)
        if ld_path.exists():
            own.update(src for _, src in cfg.parse_ld_objects(ld_path.read_text(), opts["build_path"]) if src.endswith(".c"))
        else:
            missing = True
            own.update(cfg.splat_c_sources(u["splat"]))
    if not missing:
        return progress.unit_cpp_flags(unit_name, source, version)
    compilers = cfg.load_yaml("config/compilers.yaml")
    if compiler not in compilers["units"]:
        raise progress.ScanError(f"config/compilers.yaml has no unit '{compiler}'")
    files = compilers["units"][compiler].get("files") or {}
    stray = sorted(f for f in files if f not in own)
    if stray:
        raise progress.ScanError(f"config/compilers.yaml: unit '{compiler}' file '{stray[0]}': not a C source its splat yaml names "
                                 "(code-only checkout)")
    comp = {**compilers["default"], **compilers["units"][compiler]}
    over = files.get(cfg.file_key(source))
    if over:
        comp = {**comp, **over}
    return cfg.cpp_flags(comp, comp["g"])


def scan_unit(root, unit, flags=None):
    """{unit, tu, records, defs, static_defs} for one objdiff unit (`tu` is its source: one translation unit). A record: {unit, file, name,
    size (None for a helper), static, helper, body}. `defs` holds every NON_MATCHING C definition {name: body} (the callers of a helper),
    `static_defs` the names of the static ones. A unit with no `target` (`--check`, `source_units`) is read from source alone: an
    original is a name the matching build has as INCLUDE_ASM, a helper one it lacks, and no record has a size."""
    root = Path(root)
    link = unit["name"].split("/")[0]
    if flags is None:
        flags = unit_cpp_flags(unit["name"], unit["source"])
    syms = progress.object_functions(root / unit["target"]) if unit.get("target") else None
    plain_bodies = {}                            # (a `static inline` helper is in no list of top_level, only in its bodies)
    plain_c, plain_asm = progress.top_level(progress.c_source_text(progress.preprocess(unit["source"], flags, root)), plain_bodies)
    nm_out = progress.preprocess(unit["source"], flags, root, ["-DNON_MATCHING"])
    bodies = {}
    nm_c, _ = progress.top_level(progress.c_source_text(nm_out), bodies)
    files = [unit["source"]]
    for m in progress.LINEMARKER_RE.finditer(nm_out):
        f = m.group(1)
        if f.endswith(".c") and f not in files and not f.startswith("<"):
            files.append(f)
    plain = set(plain_c) | set(plain_asm) | set(plain_bodies)
    recs = []
    for name in sorted(bodies):
        header, body = bodies[name]
        if (link, name) in SP_HELPERS:
            continue
        if name in plain_asm and (syms is None or name in syms):
            helper = False                       # an original: asm in the matching build, C here
        elif name not in plain and (syms is None or name not in syms):
            helper = True                        # a piece of the NON_MATCHING C only
        else:
            continue                             # MATCHING, or a helper the matching build shares
        recs.append({"unit": link, "name": name, "size": None if helper or syms is None else syms[name], "helper": helper,
                     "static": is_static(header, name),
                     "body": body, "where": None, "_files": files, "_source": unit["source"]})
    return {"unit": link, "tu": unit["source"], "records": recs, "defs": {n: b for n, (_, b) in bodies.items()},
            "static_defs": {n for n, (h, _) in bodies.items() if is_static(h, n)}}


# --- the classes ---------------------------------------------------------------------------------

def classify(units, registry, fixtures, families=(), replaced=frozenset(), real_alias=None, links=None):
    """Sets `class` and `evidence` on every record of `units` ([{unit, tu, records, defs, static_defs}], from `scan_unit`) and returns
    the records.

    `registry`: registry names; `fixtures`: {path: {name: via}} (`load_fixtures`: via "" for a call from a reached body, else the reached
    table that holds it; a plain set of names counts as calls); `families`: iterables of (unit, name); `replaced`: PC symbols the test
    build wraps or doubles; `real_alias`: {symbol: alias that reaches the real one}."""
    real_alias = real_alias or {}
    links = set(links or ()) | {u["unit"] for u in units}
    reg = registry_targets(registry, links)
    fam_of = {}
    for fam in families:
        members = [tuple(m) for m in fam]
        for m in members:
            if len(members) > 1:
                fam_of.setdefault(m, members)
    by_ident = collections.defaultdict(list)
    for path, idents in fixtures.items():
        for ident, via in (idents.items() if isinstance(idents, dict) else ((i, "") for i in idents)):
            by_ident[ident].append((path, via))

    def tested(unit, name):
        """(class, evidence) or None: `tested` by the registry or a call from a reached fixture body; an entry of a reached table only
        is `family` for a family member (an exercised family dispatch table), else `tested` (a dispatch call)."""
        if (unit, name) in reg:
            return "tested", f"registry {reg[(unit, name)]}"
        sym = pc_symbol(unit, name)
        refs = [f"__real_{sym}"] + ([real_alias[sym]] if sym in real_alias else [])
        if sym not in replaced:
            refs.append(sym)
        table = None
        for ref in refs:
            tag = " (__real_)" if ref.startswith("__real_") else ""
            for path, via in sorted(by_ident.get(ref, ()), key=lambda pv: (pv[1] != "", pv)):
                if not via:
                    return "tested", path + tag
                table = table or (f"{path} (table {via}){tag}")
        if table:
            return ("family" if (unit, name) in fam_of else "tested"), table
        return None

    # keyed by (translation unit, name): a static has internal linkage, so no registry name or fixture symbol reaches it; it is
    # covered only through the callers of its own TU (below)
    recs, tested_c, tested_sym = [], {}, {}       # tested_sym: {(unit, name): evidence} of the externally linked ones
    for u in units:
        tu = u.get("tu", u["unit"])
        statics = u.get("static_defs")
        if statics is None:
            statics = {r["name"] for r in u["records"] if r["static"]}
        for r in u["records"]:
            recs.append((tu, r))
        for name in u["defs"]:                    # every NON_MATCHING C definition: the possible callers of a helper
            t = None if name in statics else tested(u["unit"], name)
            if t:
                tested_c[(tu, name)] = tested_sym[(u["unit"], name)] = t
    for tu, r in recs:
        r["class"], r["evidence"] = tested_c.get((tu, r["name"]), (None, None))
    recs = [r for _, r in recs]

    # family: no credit for the same C alone (another overlay's copy has its own bindings): a member is covered only when a fixture
    # calls it (above); an uncovered one says which member is
    note = {}                                     # why an untested one is: a covered family member, a helper nobody calls
    for r in recs:
        key = (r["unit"], r["name"])
        if r["class"] or key not in fam_of:
            continue
        other = next((m for m in fam_of[key] if m != key and m in tested_sym), None)
        if other:
            note[id(r)] = f"family {other[0]} {other[1]} is {tested_sym[other][0]}, but no fixture calls this member"

    # caller: a static helper of a covered definition, to a fixed point
    for u in units:
        tu = u.get("tu", u["unit"])
        covered = {name for name in u["defs"] if (tu, name) in tested_c}
        covered |= {r["name"] for r in u["records"] if r["class"]}
        helpers = [r for r in u["records"] if not r["class"] and r["static"] and r["helper"]]
        users = {r["name"]: sorted(n for n, body in u["defs"].items()
                                   if n != r["name"] and re.search(r"\b" + re.escape(r["name"]) + r"\b", body)) for r in helpers}
        changed = True
        while changed:
            changed = False
            for r in helpers:
                caller = next((n for n in users[r["name"]] if n in covered), None)
                if not r["class"] and caller:
                    r["class"], r["evidence"] = "caller", f"called by {caller}"
                    covered.add(r["name"])
                    changed = True
        for r in helpers:
            if not r["class"]:
                note[id(r)] = f"called by {', '.join(users[r['name']])} (untested)" if users[r["name"]] else "not called"
    for r in recs:
        if not r["class"]:
            r["class"], r["evidence"] = "untested", note.get(id(r), "")
    return recs


# --- the tree ------------------------------------------------------------------------------------

def tree_families(root):
    """[[(unit, name), ...]] from tools/families.py (in process; the expected objects and the extracted asm must be there)."""
    import dupes
    import families
    blobs, _ = dupes.gather_blobs("us")
    funcs = dupes.build_functions(blobs)
    fams = families.build_families(funcs, families.scan_sources(Path(root)), Path(root), names=families.unit_names(Path(root)))
    return [[(m["unit"], m["name"]) for m in fam["members"]] for fam in fams]


def scan_tree(root, jobs=None):
    root = Path(root)
    if not (root / "objdiff.json").exists():
        raise progress.ScanError(f"{root / 'objdiff.json'} is missing (run `make`)")
    units = progress.load_units(root)
    for u in units:
        if not (root / u["target"]).exists():
            raise progress.ScanError(f"{u['target']} is missing (run `make expected`)")
    jobs = jobs or min(16, os.cpu_count() or 4)
    with concurrent.futures.ThreadPoolExecutor(jobs) as pool:
        return list(pool.map(lambda u: scan_unit(root, u), units)), sorted({u["name"].split("/")[0] for u in units})


def run(root):
    scanned, links = scan_tree(root)
    replaced, alias = replaced_symbols()
    regs = runner_registrations(root)
    recs = classify(scanned, set(regs), load_fixtures(root, registrations=regs), tree_families(root), replaced, alias, links)
    for r in recs:
        r["where"] = def_line(root, r.pop("_files"), r["name"], r.pop("_source"))
        del r["body"]
    return recs


# --- the source-only check (`--check`, make hygiene) ------------------------------------------------------------------------
#
# The full run reads the build (sizes, families) and walks every fixture function: minutes. `--check` answers only "has every
# FUNCTIONAL function a test?", from source: the game units that mention NON_MATCHING (`source_units`), the registry keys, and for
# the rest the same walk (`Walk`) over the few fixtures that can matter (`check_fixtures`). The expensive part of a fixture, the
# parse of every function body for its stores and taints, runs per file in worker processes (`fixture_summary`), so the global
# withdrawal rules (a store or `&` in any fixture withdraws the credit of a file-scope name) still see every fixture.

UNIT_PATH_RE = re.compile(r"^src/(?:ovl/)?([^/]+)/")


def source_units(root):
    """([{name, source, target: None}] of the game C files that mention NON_MATCHING, [every link unit name]): the objdiff units
    (`configure.py`: every .c under src/ but src/pc/, the link unit its directory), read without a build. A file that never names
    NON_MATCHING has no FUNCTIONAL definition."""
    root = Path(root)
    out, links = [], set()
    for p in sorted((root / "src").rglob("*.c")):
        rel = p.relative_to(root).as_posix()
        m = UNIT_PATH_RE.match(rel)
        if rel.startswith("src/pc/") or not m:
            continue
        links.add(m.group(1))
        if "NON_MATCHING" in p.read_text(errors="replace"):
            out.append({"name": f"{m.group(1)}/{p.stem}", "source": rel, "target": None})
    return out, sorted(links)


def fixture_summary(root, rel, flags=None, cc="gcc"):
    """What `check_fixtures` needs of one fixture, computed in a worker process: {defs, heads, decls, types, known} as `load_fixtures`
    reads them, `mentions` (the identifiers of its definitions' texts: bodies and initialisers), `exports` (its externally linked
    definitions), `taint` (`Walk.gtaint` of this file alone: the file-scope keys it may write in an unrecognised form or read whole)
    and `stores` (the extern file-scope names its functions store to)."""
    heads, decls = {}, {}
    code = STRING_RE.sub('""', project_text(fixture_preprocess(root, rel, flags, cc)))
    toks = TOKEN_RE.findall(strip_unevaluated(code, keep_members=True))
    m = _matches(toks)
    defs = file_scope(code, heads, decls)
    types = _typedef_names(toks, m)
    known = (frozenset(_enumerators(toks, m)), frozenset(_noreturn_names(toks, m)))
    w = Walk({rel: defs}, {rel: heads}, {rel: decls}, set(), {rel: types}, {rel: known})
    mentions = set()
    for _, entries in defs.values():
        for _, text in entries:
            mentions.update(IDENT_RE.findall(text))
    return {"defs": defs, "heads": heads, "decls": decls, "types": types, "known": known, "mentions": mentions,
            "exports": {n for n, (static, _) in defs.items() if not static}, "taint": w.gtaint(),
            "stores": {k[1] for k in w.gstores() if k and k[0] == ""}}


def _summary_job(args):
    return fixture_summary(*args)


def check_fixtures(root, registrations, want, jobs=None, flags=None, cc="gcc"):
    """{path: {name: via}} as `load_fixtures`, but for the names in `want` only, from the fixtures that can credit one: those whose
    definitions name one, closed under (a) every fixture that defines an externally linked name the walk looks up (so a call
    resolves to the same callee: a double, a stub, a shared helper), (b) every fixture that stores to an extern file-scope name
    the walk reads
    (so a pointer's sources are all counted), both on demand: the walk records the names and file-scope keys it looked up, and
    walks again with their definers and storers added; and (c) every fixture that names an externally linked non-entry name the
    set defines (a call site that may reach a function or pass it a pointer, a read of a table or pointer). The withdrawal sets (`Walk.gtaint`) come from every fixture.
    A fixture outside the set can only add credit, so a name this walk credits the full walk (`load_fixtures`) credits too.
    Returns (refs, fixtures walked, fixtures in all)."""
    import multiprocessing
    root = Path(root)
    d = root / FUNCTEST_DIR
    paths = [f"{FUNCTEST_DIR}/{p.name}" for p in sorted(d.glob("*.c")) if p.name not in NOT_FIXTURES]
    flags = fixture_flags() if flags is None else flags
    jobs = jobs or min(16, os.cpu_count() or 4)
    with concurrent.futures.ProcessPoolExecutor(jobs, mp_context=multiprocessing.get_context("fork")) as pool:
        got = dict(zip(paths, pool.map(_summary_job, [(root, p, flags, cc) for p in paths], chunksize=4)))
    definers, storers = collections.defaultdict(set), collections.defaultdict(set)
    hard, alias = set(), set()
    for p, g in got.items():
        for n in g["exports"]:
            definers[n].add(p)
        for n in g["stores"]:
            storers[n].add(p)
        hard |= g["taint"][0]
        alias |= g["taint"][1]
    named_by = collections.defaultdict(set)
    for p, g in got.items():
        for n in g["mentions"]:
            named_by[n].add(p)
    entry_names = set(registrations.values())
    sel = set().union(set(), *(named_by.get(n, ()) for n in want))
    while True:
        # (c) every fixture that names an externally linked non-entry name a selected one defines: a call site that may reach
        # a function, a read of a table or pointer
        todo = set(sel)
        while todo:
            fns = {n for p in todo for n in got[p]["exports"] if n not in entry_names}
            todo = set().union(set(), *(named_by.get(n, ()) for n in fns)) - sel
            sel |= todo
        entries = {e for e in registrations.values() if len(definers.get(e, ())) == 1 and next(iter(definers[e])) in sel}
        w = _TrackWalk({p: got[p]["defs"] for p in sel}, {p: got[p]["heads"] for p in sel}, {p: got[p]["decls"] for p in sel},
                       entries, {p: got[p]["types"] for p in sel}, {p: got[p]["known"] for p in sel})
        w._gtaint = (hard, alias)
        refs = w.run()
        new = set().union(set(), *(definers.get(n, ()) for n in w.exported.asked),
                          *(storers.get(k[1], ()) for k in w.gstores().asked if k and k[0] == "")) - sel
        if not new:
            break
        sel |= new                                 # a name the walk looked up has a definition or a store outside: walk again
    return {p: {n: v for n, v in r.items() if n in want} for p, r in refs.items()}, len(sel), len(paths)


class _Asked(collections.defaultdict):
    """A dict that remembers the keys `get` was asked for."""

    def __init__(self, *a):
        super().__init__(*a)
        self.asked = set()

    def get(self, key, default=None):
        self.asked.add(key)
        return super().get(key, default)


class _TrackWalk(Walk):
    """`Walk` over a subset of the fixtures that records the external names (`exported.asked`) and the file-scope keys
    (`gstores().asked`) it looked up, so `check_fixtures` can add the fixtures that define or store them and walk again."""

    def __init__(self, *a, **k):
        super().__init__(*a, **k)
        exported = _Asked(list)
        exported.update(self.exported)
        self.exported = exported

    def gstores(self):
        if self._gstores is None:
            got = super().gstores()
            self._gstores = _Asked(list)
            self._gstores.update(got)
        return self._gstores


def _scan_job(args):
    return scan_unit(*args)


def check(root, jobs=None, unit_flags=None, flags=None, replaced=None):
    """(records, fixtures walked, fixtures in all) of `--check`: the classes as `classify` gives them, without families or sizes.
    `unit_flags` (cpp flags of every game unit), `flags` (the fixtures') and `replaced` ((symbols, real aliases), else
    `replaced_symbols`) are for synthetic trees."""
    import multiprocessing
    root = Path(root)
    units, links = source_units(root)
    jobs = jobs or min(16, os.cpu_count() or 4)
    with concurrent.futures.ProcessPoolExecutor(jobs, mp_context=multiprocessing.get_context("fork")) as pool:
        scanned = list(pool.map(_scan_job, [(root, u, unit_flags) for u in units]))
    replaced, real_alias = replaced if replaced is not None else replaced_symbols()
    regs = runner_registrations(root, flags)
    reg = registry_targets(set(regs), links)
    want = set()
    for u in scanned:
        statics = u["static_defs"]
        helpers = {r["name"] for r in u["records"] if r["static"] and r["helper"]}
        names = {r["name"] for r in u["records"] if not r["static"]}
        # a possible caller of a static helper: any externally linked definition of the TU that names one
        names |= {n for n, body in u["defs"].items() if n not in statics and helpers & set(IDENT_RE.findall(body))}
        for n in names:
            if (u["unit"], n) not in reg:
                sym = pc_symbol(u["unit"], n)
                want |= {sym, f"__real_{sym}"} | ({real_alias[sym]} if sym in real_alias else set())
    fixtures, walked, total = check_fixtures(root, regs, want, jobs, flags) if want else ({}, 0, 0)
    recs = classify(scanned, set(regs), fixtures, (), replaced, real_alias, links)
    for r in recs:
        r["where"] = def_line(root, r.pop("_files"), r["name"], r.pop("_source"))
        del r["body"]
    return recs, walked, total


def counts(recs):
    c = collections.Counter(r["class"] for r in recs)
    return {k: c.get(k, 0) for k in CLASSES}


def table(recs):
    rows = [("unit", "file:line", "name", "size", "class", "evidence")]
    rows += [(r["unit"], r["where"], r["name"], "-" if r["size"] is None else str(r["size"]), r["class"], r["evidence"]) for r in recs]
    widths = [max(len(row[i]) for row in rows) for i in range(5)]
    return "\n".join("  ".join(v.ljust(w) for v, w in zip(row[:5], widths)) + "  " + row[5] for row in rows)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--untested", action="store_true", help="list only the untested functions, largest first")
    ap.add_argument("--json", action="store_true", help="print the rows and counts as JSON")
    ap.add_argument("--fail-on-untested", action="store_true", help="exit 1 if any function is untested")
    ap.add_argument("--check", action="store_true",
                    help="source-only check (make hygiene): no build, no sizes or families; print the untested rows and one line, "
                         "exit 1 if any")
    args = ap.parse_args(argv)
    os.chdir(ROOT)                                # configure's config/ paths are relative to the project root
    if args.check:
        import time
        t0 = time.monotonic()
        try:
            recs, walked, total = check(ROOT)
        except (progress.ScanError, OSError) as e:
            print(f"untested_functional --check: {e}", file=sys.stderr)
            return 2
        n = counts(recs)
        bad = sorted((r for r in recs if r["class"] == "untested"), key=lambda r: (r["unit"], r["where"] or "", r["name"]))
        if bad:
            print(table(bad))
        status = f"FAIL: {n['untested']} FUNCTIONAL function(s) with no test" if bad else "ok"
        print(f"untested_functional --check: {status} ({len(recs)} FUNCTIONAL definitions: tested {n['tested']}, caller "
              f"{n['caller']}, untested {n['untested']}; {walked} of {total} fixtures walked; {time.monotonic() - t0:.1f} s)")
        return 1 if bad else 0
    try:
        recs = run(ROOT)
    except (progress.ScanError, OSError) as e:
        print(f"untested_functional: {e}", file=sys.stderr)
        return 2
    n = counts(recs)
    if args.untested:
        recs = sorted((r for r in recs if r["class"] == "untested"), key=lambda r: (-(r["size"] or 0), r["unit"], r["name"]))
    else:
        recs = sorted(recs, key=lambda r: (r["unit"], r["where"] or "", r["name"]))
    if args.json:
        print(json.dumps({"counts": n, "functions": recs}, indent=1))
    else:
        print(table(recs))
        print(" ".join(f"{k} {v}" for k, v in n.items()) + f" (total {sum(n.values())})")
    return 1 if args.fail_on_untested and n["untested"] else 0


if __name__ == "__main__":
    sys.exit(main())
