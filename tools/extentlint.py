#!/usr/bin/env python3
"""extentlint.py --range A B     : the functions of every .c file under src/ that changed between the commits A and B (B's text against A's), in every unit
                                  they touch. Reads B's files and B's include/ from git, so it runs from any checkout that has both commits; the working tree is
                                  not looked at. Proven renames preserve inherited declaration shapes/counts (visible, not counted). Exit 0 clean,
                                  1 findings, 2 usage or setup error (a commit that does not resolve, git missing).
   extentlint.py ORIG NEW FUNC... : lint the new C of the listed functions for the review classes of swarm runs 3 to 6c (the swarm's call).
   extentlint.py --tree DIR...   : the same over every function of every .c file under the directories (ORIG empty: every line counts as added).
   extentlint.py --selftest      : the recall cases of the review waves and their fixed forms.
Run it as `.venv/bin/python tools/extentlint.py ...` (stdlib only). Known recall gaps: `docs/extentlint-known-gaps.md`.

Every check from 2 on matches the NORMAL FORM of the function text (comments gone, multiword types spelled the project's way, whitespace that does not
separate two words gone, redundant parentheses gone: `Norm`), so an equivalent spelling cannot hide a defect; a hit quotes the original text.

Prints one 'LINT <func>: <problem>' line per hit and exits 1 if there is any. Checks only the listed functions' bodies
and the declarations added to the file (lines not in ORIG).

Checks: 1 a declaration without a prototype; 2 a scalar extern whose address is used; 3 a view wider than the field it starts at, from
`&rec->fNN` (any wider cast, also a word over a halfword: `*(u32 *)&arg0->f15C`, `*(u16 *)&arg0->fAC`), or a `(T *)&rec->f` indexed; 3b the same
for a global `(T *)&D_x`; 4 a left shift of a signed/narrow variable or FIELD (`r->f44 << 8`, `p.f0C << 9`, `(*r).x << n`, `((r->f44)) << (n)`, any count, also 0, every comma declarator; run 8), unless the operand is cast to
an unsigned 32-bit type first (the cast covers the whole operand: `(u32)*p`, `(u32)*(s16 *)&p[2]`, `(u32)*(s16 *)&r->f44`; r6); 4b Player_work reached through anything but a `PL_WORK` view (`(u8 *)Player_work`, `Player_work + N`, `Player_work[N]`, a
byte-pointer local initialised from it, parentheses anywhere; N a literal, a local set once, or any expression: unevaluable is refused unless tagged) at an offset plwork.h names (run 8); 5 `&rec->f00` (or `(u8 *)&rec->fNN` of a field smaller than 8 bytes) passed as
a call argument: the callee takes the record (or an aggregate), pass `(u8 *)rec` / `(u8 *)rec + 0xOFF /* PS1-layout */`; 6 an array indexed past
its declared extent (`extern T D_x[N]` and `D_x[K]`, K >= N), and a pointer set to such an array, advanced by a do/while and dereferenced after
the loop (one past the end); 7 repeated declarations of a function or extern in a file. Compare externs by C name even with
an asm label. A prototype in each arm of one PS1-exact split is seen once per build.
10 an empty-paren declaration of a function the file defines with parameters. Checks 1 and 10 pass only the ruled sites of RULED_EMPTY_PAREN (path,
function and exact declaration line, each citing its ruling; m7-mainname34 r1).
8 / 8b (run 10) a byte-offset view of a record without the `/* PS1-layout */` tag: `*(T *)((u8 *)x + 0xN)`, `(u8 *)x + 0xN` (an argument), `((u8 *)x)[0xN]`, and `P[0xN]` / `P + 0xN` for a `u8 *` / `s8 *` local or parameter that is not a table, string or buffer alias; the tag covers a line with one view, several views of a call each need a tag right after them; a `/* PS1-layout: ... */` comment line covers the run of statements below it; the added lines come from a line diff. (r6) `*p + 8`, `*(u8 *)p + 8` add to a LOADED value, not to the pointer (`*(p + 8)` and `*(u8 *)(p + 8)` do); a pointer set to a
string, `D_x`, `D_x + i`, `&D_x[i]`, a local array (`buf + 4`, `&buf[i]`), another such alias, bare or through a cast, is a table alias, also for a non-byte pointer when `D_x` is a table
declared in the file, and a cast back to `u8 *` of it stays exempt.
Plain bytes are no record (m7-hooklint20a): `char name[N]` or `u8 buf[N]` in the function, a byte array the file defines and a pointer into it, and a pointer whose
every value is text (`text_pointers`: the one text rule, m7-bindings20afix2). Any other `u8 *` / `char *` (a parameter, a loaded pointer) could be a game record
and stays reported; where it is bytes, `/* byte buffer NAME[, NAME]: REASON */` in its function (or right above it) records that. A mark without a name, a reason or
such a pointer is reported itself, and so is one whose pointer has a source that is not proven plain bytes (the list of what is allowed
is above `C_SCALARS`; m7-hooklint20afix1).

The declaration reader (`read_decl`, used by `decl_info`) takes `T a, *b = 0, (c), d[3];` with `*`, any number of qualifiers after a `*` and redundant parentheses as
declarator boundaries, and the alias scan of check 4b finds one alias per declarator. Check 3c (m7-swarm8-fix r5) is a small expression walker, not a C parser: it keeps
the provenance (field, field size, byte offset, element size) of a pointer local from its last unconditional assignment, ends it at a conditional assignment, `p++`,
`p += k` or `&p`, scopes it by block, evaluates offsets and indices with `const_value` (literals with suffixes, sums, `sizeof(T)`, locals set once, `#define N 8`), and checks
`*P`, `P[i]`, `P->m` (at or past the field's end) and a pointer formed beyond one past the end; a load added to (`*(u8 *)&r->f + 1`) is not pointer arithmetic. The record's own
field size comes from its declared type (the shared record headers, the headers the file includes, its own typedefs); a record type the lint cannot read gives no
verdict. Known limits: a function-pointer declarator (`void (*g)(u8 *)`) hides only itself; K&R parameter lists and declarations written through a macro are not read;
`struct S *p, b = -1;` (a `struct` tag in front of the type) is not read, so `b` is not checked: the project spells records through typedefs; check 3c does not expand
macros (only a plain `#define NAME constant`), follows no pointer through a call, an array of pointers or a struct member, merges no control flow (a pointer assigned in
a branch or a loop has no provenance afterwards), and judges the access's first byte, not its width; a failure inside the walker prints `WARN` on stderr and skips the
function. Check 11 reads whole declaration statements (comments, strings and preprocessor lines blanked) and every comma declarator.

Check 3d (r7, m7-headers6) is the EXTENT check: the bytes an access or a call argument touches against the size of the object the pointer points into.
`TypeDB` reads the record types (typedef struct/union with natural alignment) from include/*.h, include/ovl/*.h and the file's own text, and takes an
asserted size (`STATIC_ASSERT(sizeof(T) == N, tag)`, `PS1_LAYOUT(T, N)`) as the size; a tag with "partial" (StgRec) means the real size is unknown, and a type whose
computed layout disagrees with its assert gives no verdict. The extent of a pointer is known for (a) a local of a complete record type that is a VIEW (set once, from
`(T *)((u8 *)rec + 0xN)`, `&rec->member` or another pointer, never stepped), (b) `&local.member` / `&rec->member` (the member's size) and (c) `(T *)rec->array`
(the array member). A parameter or a partial type has no extent; a cast to a partial type forgets it. Hits: a `*(T *)((u8 *)v + N)`, `v->m`, `v[i]` or `(u8 *)v + N` that
leaves the extent; a cast to a complete type larger than what is left (`[3d] ... is a view of 0x24 bytes (T) over an object with 0x14`); and a call argument whose
extent is smaller than the bytes the callee touches through it: `CALLEE_NEED` is a small hand-kept table (callee -> argument index -> bytes, each entry with the review
or source that established it). The fix is a view that covers the bytes (a bigger typed view from the enclosing record, tagged PS1-layout) or passing the enclosing
record, never an untouched tag: the `/* PS1-layout */` tag does NOT waive an extent hit. `extentlint.py --selftest` runs the wave 13 and 14 recall cases and their
fixed forms. Check 3e rejects an s32/s16 pointer cast in a Math_round_fixed_to_s16 argument, including tagged casts: this callee indexes three elements of
each argument, so callers must pass real arrays (typically a motion/position view's `.values` member)."""
import contextlib, difflib, itertools, os, re, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fieldmacros  # noqa: E402  (StgRec's field-list regions, m7-rectype1)

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))     # the checkout this file lives in (tools/..); the worktree the tool runs in wins, see `_root`
ROOT_OVERRIDE = None        # --range: a directory holding the include/ of commit B
SIZE = {"u8": 1, "s8": 1, "char": 1, "u16": 2, "s16": 2, "short": 2, "u32": 4, "s32": 4, "int": 4, "uint8": 1, "sint8": 1, "uint16": 2, "sint16": 2,
        "uint32": 4, "sint32": 4, "StgPos": 8, "SVECTOR": 8, "Bytes8": 8, "B8": 8, "Raw8Copy": 8, "VECTOR": 16, "MATRIX": 32, "StgSub": 8, "Ent8": 8,
        "StgEnt8": 8}
FIELD = re.compile(r"^\s+([A-Za-z_]\w*)\s+(\w+)(?:\[(0x[0-9A-Fa-f]+|\d+)\])?;", re.M)
STRUCT = re.compile(r"typedef\s+struct(?:\s+\w+)?\s*\{(.*?)\}\s*(\w+)\s*;", re.S)


BY_STRUCT = {}      # struct name -> {field: size} of the header structs (check 3c: the field of the record's own type)



def addr_taken(b, d):
    """r8: `&d` as the UNARY address-of. `a && d` (logical and) and `a & d` (bitwise and with the scalar's value) are not: a unary `&` follows an operator
    token (`&&`, `||`, `&`, `+`, `=`, `(`, `,` ...), a cast `(T)` or `return`/`case`, never an operand (identifier, number, `)` that closes an expression, `]`), and is
    never the second half of `&&` (the `&` that touches another `&`). A cast type may carry `const`/`volatile`."""
    for m in re.finditer(r"&\s*" + d + r"\b", b):
        if m.start() and b[m.start() - 1] == "&":                # `a &&d` / `a && d`: the second & of a logical and (a standalone `& &d`, `x && &d` has a space)
            continue
        before = b[:m.start()].rstrip()
        if not before:
            return True
        w = re.search(r"([A-Za-z_]\w*)$", before)
        if w:
            if w.group(1) in ("return", "case", "sizeof", "else", "do"):
                return True
            continue                                             # `x & d`: bitwise and
        if before.endswith(")"):                                 # `(u8 *)&d` is a cast before the address-of; `(x) & d` a bitwise and
            c = re.search(r"\(([^()]*)\)$", before)
            if c:
                t = re.sub(r"\b(?:const|volatile|register)\b", " ", c.group(1)).strip()      # `(const u32)`, `(volatile u32 *)`
                if re.fullmatch(r"(?:(?:unsigned|signed|struct)\s+)?[A-Za-z_]\w*(?:\s+\w+)*\s*\**\s*", t) and (
                        "*" in t or t.split()[0] in SIZE or t.split()[0] in ("void", "unsigned", "signed", "long", "struct") or t[:1].isupper()):
                    return True
            continue
        if re.search(r"[\w\]]$", before):                         # a number or `]` before: binary
            continue
        return True                                              # after an operator token (`&&`, `&`, `+`, `=`, `(`, `,` ...): unary
    return False

def parse_structs(text, sizes, by=None):
    """Field name -> size in bytes of every typedef'd struct in `text` (unions and nested braces are skipped); adds the struct's own size to `sizes` when known."""
    fields = {}
    text = fieldmacros.expand(text)
    for m in STRUCT.finditer(text):
        body = re.sub(r"/\*.*?\*/", "", m.group(1), flags=re.S)
        if "{" in body or "union" in body:
            continue
        total = 0
        for f in FIELD.finditer(body):
            sz = sizes.get(f.group(1))
            if sz is None:
                total = None
                continue
            sz *= int(f.group(3), 0) if f.group(3) else 1
            fields[f.group(2)] = min(fields.get(f.group(2), sz), sz)
            if by is not None:
                by.setdefault(m.group(2), {})[f.group(2)] = sz
            if total is not None:
                total += sz
        if total:
            sizes.setdefault(m.group(2), total)
    return fields


def _root():
    """The tree whose include/ the lint reads: the --range commit's, else the worktree the tool runs in, else the checkout this file lives in."""
    if ROOT_OVERRIDE:
        return ROOT_OVERRIDE
    return os.getcwd() if os.path.isdir(os.path.join(os.getcwd(), "include", "ovl")) else ROOT


@contextlib.contextmanager
def at_root(root):
    """Lint against the `include/` under `root` (m7-lintrename1: the range base's headers), then restore the caller's: ROOT_OVERRIDE
    and the header struct table BY_STRUCT (which header_fields fills from the root's headers) are saved and put back, so the base's
    record layouts never leak into the head's verdict."""
    global ROOT_OVERRIDE
    was, saved = ROOT_OVERRIDE, {k: dict(v) for k, v in BY_STRUCT.items()}
    ROOT_OVERRIDE = root
    BY_STRUCT.clear()
    try:
        yield
    finally:
        ROOT_OVERRIDE = was
        BY_STRUCT.clear()
        BY_STRUCT.update(saved)


def header_fields():
    root = _root()
    sizes = dict(SIZE)
    fields = {}
    for d in ("include/ovl", "include"):
        p = os.path.join(root, d)
        for fn in sorted(os.listdir(p)) if os.path.isdir(p) else []:
            if fn.endswith(".h") and fn in ("stgrec.h", "stgpos.h", "shlrec.h", "titlectl.h", "stganim.h"):
                fl = parse_structs(open(os.path.join(p, fn)).read(), sizes, BY_STRUCT)
                for k, v in fl.items():
                    fields[k] = min(fields.get(k, v), v)
    return sizes, fields



_hdr_cache = {}


def include_structs(text, sizes, by):
    """Adds the typedef'd structs of the headers `text` includes (recursively) to `sizes` and `by` (field sizes of the record types a file can declare a pointer to)."""
    root = _root()
    todo, done = re.findall(r'#include\s+"([^"]+)"', text), set()
    while todo:
        h = todo.pop()
        if h in done:
            continue
        done.add(h)
        for d in ("include/ovl", "include"):
            p = os.path.join(root, d, h)
            if os.path.isfile(p):
                key = os.path.realpath(p)
                if key not in _hdr_cache:
                    t = open(p, errors="replace").read()
                    _hdr_cache[key] = (t, re.findall(r'#include\s+"([^"]+)"', t))
                t, inc = _hdr_cache[key]
                parse_structs(t, sizes, by)
                todo += inc
                break



# ---- run 8: types of fields (check 4) and the named offsets of PL_WORK (check 4b) ----
INT_T = r"(?:u8|s8|u16|s16|u32|s32|int|short|char|unsigned|uint8|sint8|uint16|sint16|uint32|sint32)"
KEYWORDS = {"return", "else", "case", "goto", "sizeof", "if", "while", "for", "switch", "do", "typedef", "struct", "union", "enum", "break", "continue"}
QUALS = ("register", "static", "const", "volatile", "auto", "extern")
SIGNED_T = {"s8", "s16", "s32", "int", "short", "char", "sint8", "sint16", "sint32"}
NARROW_U = {"u8": 8, "u16": 16, "uint8": 8, "uint16": 16}
UNSIGNED32 = {"u32", "uint32", "unsigned"}
HEADERS = ("stgrec.h", "stgpos.h", "shlrec.h", "titlectl.h", "stganim.h", "plwork.h")
_inc_cache = {}


CANON_RULES = [
    (r"\bunsigned\s+(?:long\s+)?(?:int|long)\b", lambda m: "u32"),
    (r"\bunsigned\s+short(?:\s+int)?\b", lambda m: "u16"),
    (r"\bunsigned\s+char\b", lambda m: "u8"),
    (r"\bsigned\s+(?:long\s+)?(?:int|long)\b", lambda m: "s32"),
    (r"\bsigned\s+short(?:\s+int)?\b", lambda m: "s16"),
    (r"\bsigned\s+char\b", lambda m: "s8"),
    (r"\b(?:long|short)\s+int\b", lambda m: "s32" if m.group(0).startswith("long") else "s16"),
    (r"\bunsigned\b", lambda m: "u32"),
]


def canon(text):
    """`text` with the multiword C integer types spelled as the project's (`unsigned int` -> u32, `unsigned short` -> u16, `signed char` -> s8, a bare `unsigned` -> u32)."""
    for pat, rep in CANON_RULES:
        text = re.sub(pat, rep, text)
    return text


def strip_comments(text):
    """`text` with every comment replaced by spaces (newlines kept), so indices and line numbers stay."""
    return re.sub(r"/\*.*?\*/|//[^\n]*", lambda m: re.sub(r"[^\n]", " ", m.group(0)), text, flags=re.S)


# ---- the normal form every check after the declarations works on (m7-swarm8-fix r3) ----
# The reviews kept finding the same class: an equivalent spelling (parentheses around a plain operand, a space or a newline before a call's `(`, a
# comment in a cast) hides a defect from a pattern written for one spelling. So the function text is normalised once, with a map back to the original
# text: comments gone, multiword types spelled the project's way, every whitespace run that does not separate two words gone, and the redundant
# parentheses (around an identifier, a member chain, a literal, a cast group, or around one whole group) gone. The checks match this form only.
TYPEISH = set(re.findall(r"[a-z]\w*", INT_T)) | {"void", "long", "signed", "float", "double", "size_t"}
_type_words = set()                 # struct / typedef names of the file being linted (set by lint())
_norm_cache = {}


def _w(ch):
    return ch.isalnum() or ch == "_"


def _typeish(word):
    return word in TYPEISH or word in SIZE or word in _type_words or word.endswith("_t")


def _msub(s, m, pat, rep, flags=0):
    """re.sub over `s` that keeps the index map `m` (a replaced chunk maps every character to the chunk's first)."""
    out, om, pos = [], [], 0
    for x in re.finditer(pat, s, flags):
        out.append(s[pos:x.start()])
        om += m[pos:x.start()]
        r = rep(x)
        out.append(r)
        om += [m[x.start()]] * len(r)
        pos = x.end()
    out.append(s[pos:])
    om += m[pos:]
    return "".join(out), om


def _squeeze(s, m):
    out, om, i, n = [], [], 0, len(s)
    while i < n:
        if not s[i].isspace():
            out.append(s[i])
            om.append(m[i])
            i += 1
            continue
        j = i
        while j < n and s[j].isspace():
            j += 1
        prev, nxt = (out[-1] if out else ""), (s[j] if j < n else "")
        if prev and nxt and ((_w(prev) and (_w(nxt) or nxt == "*")) or (prev == nxt and prev in "+-&|") or (prev == "/" and nxt == "*")):
            out.append(" ")
            om.append(m[j] if j < n else m[i])
        i = j
    return "".join(out), om


def _closes_cast(s, k):
    """True when the `)` at `k` closes a cast group `(T)` / `(T *)`."""
    o = match_open(s, k)
    mm = re.fullmatch(r"([A-Za-z_]\w*)\s*(\**)", s[o + 1:k]) if o >= 0 else None
    return bool(mm and (mm.group(2) or _typeish(mm.group(1))))


def _drop_one_pass(s, m):
    stack, pairs = [], []
    for i, ch in enumerate(s):
        if ch == "(":
            stack.append(i)
        elif ch == ")" and stack:
            pairs.append((stack.pop(), i))
    pairs.sort()
    drop, last = set(), -1
    for o, c in pairs:
        if o <= last:
            continue
        content = s[o + 1:c]
        prev, nxt = (s[o - 1] if o else ""), (s[c + 1] if c + 1 < len(s) else "")
        prev_ok = (not prev) or (not _w(prev) and prev not in "])" ) or (prev == ")" and _closes_cast(s, o - 1))
        ok = False
        if content.startswith("(") and match_close(content, 0) == len(content) - 1:
            ok = True                                                   # `((x))`: the outer pair is redundant, whoever precedes it
        elif prev_ok and content:
            if re.fullmatch(r"[A-Za-z_]\w*", content):                  # `(r)`, `(pl)`, `(Player_work)`: not a cast `(T)`
                amb = bool(nxt) and (_w(nxt) or nxt in "(&*!~-")
                ok = not _typeish(content) and (not amb or content[0].islower() or content.startswith("D_"))
            elif re.fullmatch(r"(?:[A-Za-z_]\w*(?:(?:->|\.)\w+|\[[^\[\]]*\])*|(?:0[xX][0-9A-Fa-f]+|\d+)[uUlL]*)", content):
                ok = True                                               # `(r->f44)`, `(a[2])`, `(8)`
            elif re.fullmatch(r"&[A-Za-z_]\w*(?:(?:->|\.)\w+|\[[^\[\]]*\])*", content):
                ok = not (nxt in "[.(" or s.startswith("->", c + 1))     # `(&r->f00)`, but not `(&a)[1]`
            elif re.fullmatch(r"(?:\(\s*\w+\s*\**\s*\))+(?:[A-Za-z_]\w*(?:(?:->|\.)\w+|\[[^\[\]]*\])*|(?:0[xX][0-9A-Fa-f]+|\d+)[uUlL]*)", content):
                ok = not (nxt in "[.(" or s.startswith("->", c + 1))     # `((u8 *)Player_work)` but not `((T *)x)->f`, `((T *)x)[i]`
        if ok:
            drop.update((o, c))
            last = c
    if not drop:
        return s, m, False
    out, om = [], []
    for i, ch in enumerate(s):
        if i in drop:
            nx = s[i + 1] if i + 1 < len(s) else ""
            if out and _w(out[-1]) and _w(nx):                      # `x(y)` -> `x y` is not `xy`
                out.append(" ")
                om.append(m[i])
            continue
        out.append(ch)
        om.append(m[i])
    return "".join(out), om, True


class Norm:
    """The normal form `n` of a function text, `m[i]` the index in the original text of `n[i]`; `raw` the original text, `nc` the original without comments."""

    def __init__(self, raw):
        self.raw, self.nc = raw, strip_comments(raw)
        s, m = self.nc, list(range(len(raw)))
        for pat, rep in CANON_RULES:
            s, m = _msub(s, m, pat, rep)
        s, m = _squeeze(s, m)
        for _ in range(40):
            s, m, again = _drop_one_pass(s, m)
            if not again:
                break
        self.n, self.m = s, m

    def line(self, i):
        """The 0-based line of the original text that `n[i]` comes from."""
        return self.raw.count("\n", 0, self.m[min(i, len(self.m) - 1)] if self.m else 0)

    def disp(self, i, j):
        """The original text of `n[i:j]`, comments dropped, whitespace collapsed (what a hit quotes)."""
        if not self.m:
            return ""
        a = self.m[min(i, len(self.m) - 1)]
        b = self.m[j] if j < len(self.m) else len(self.nc)
        return re.sub(r"\s+", " ", self.nc[a:max(b, a + 1)]).strip()


def normalize(text):
    v = _norm_cache.get(text)
    if v is None:
        v = _norm_cache[text] = Norm(text)
    return v




def struct_types(text):
    """struct typedef name -> {field: type name} (nested unions/structs are flattened; a field defined twice keeps the riskier type)."""
    text = canon(strip_comments(fieldmacros.expand(text)))              # field-list macros, then comments: `signed /* t */ int` is one type
    out = {}
    for m in re.finditer(r"typedef\s+struct(?:\s+\w+)?\s*\{", text):
        i, depth = m.end(), 1
        while i < len(text) and depth:
            depth += (text[i] == "{") - (text[i] == "}")
            i += 1
        nm = re.match(r"\s*(\w+)\s*;", text[i:])
        if not nm:
            continue
        flds = {}
        for stmt in text[m.end():i - 1].replace("{", ";").replace("}", ";").split(";"):
            d = re.match(r"\s*(?:const\s+|volatile\s+)*([A-Za-z_]\w*)\s+(.+)$", stmt, re.S)
            if not d or d.group(1) in ("struct", "union", "typedef", "enum"):
                continue
            for one in d.group(2).split(","):
                f = re.match(r"\s*(\**)\s*(\w+)\s*(?:\[[^\]]*\])?\s*$", one)
                if not f:
                    continue
                ty, name = (d.group(1) if not f.group(1) else d.group(1) + "*"), f.group(2)
                if name in flds and flds[name] not in SIGNED_T and ty in SIGNED_T:
                    flds[name] = ty
                elif name not in flds:
                    flds[name] = ty
        out[nm.group(1)] = flds
    return out


def seen_types(text):
    """Struct types of the headers the file sees: the shared record headers, plus every header it includes (recursively), plus its own typedefs."""
    root = _root()
    todo = [h for h in HEADERS] + re.findall(r'#include\s+"([^"]+)"', text)
    types, done = {}, set()
    while todo:
        h = todo.pop()
        if h in done:
            continue
        done.add(h)
        for d in ("include/ovl", "include", "include/psyq"):
            p = os.path.join(root, d, h)
            if os.path.isfile(p):
                key = os.path.realpath(p)
                if key not in _inc_cache:
                    t = open(p, errors="replace").read()
                    _inc_cache[key] = (struct_types(t), re.findall(r'#include\s+"([^"]+)"', t))
                st, inc = _inc_cache[key]
                types.update(st)
                todo += inc
                break
    types.update(struct_types(text))
    return types


def plwork_fields():
    """[(offset, size, name)] of the named fields of PL_WORK (the STG_OFF asserts of plwork.h; the size from the field's type)."""
    root = _root()
    p = os.path.join(root, "include", "plwork.h")
    if not os.path.isfile(p):
        return []
    t = open(p, errors="replace").read()
    types = struct_types(t).get("PL_WORK", {})
    sizes = dict(SIZE)
    for d in ("include/ovl", "include"):
        for h in ("stgpos.h",):
            q = os.path.join(root, d, h)
            if os.path.isfile(q):
                parse_structs(open(q).read(), sizes)
    out = []
    for m in re.finditer(r"STG_OFF\(\s*PL_WORK\s*,\s*(\w+)\s*\)\s*==\s*(0x[0-9A-Fa-f]+|\d+)", t):
        name = m.group(1)
        out.append((int(m.group(2), 0), sizes.get(types.get(name, ""), 1), name))
    return sorted(out)


CHAIN = (r"(?:\(\s*\*\s*\w+\s*\)|\(\(\s*\w+\s*\*\s*\)\s*\w+\)|\(\s*\w+\s*\)(?=\s*(?:->|\.))|[A-Za-z_]\w*)"
         r"(?:\s*(?:->|\.)\s*\w+|\s*\[[^\]\n]*\])*")
CAST = r"\(\s*" + INT_T + r"\s*\)"
LITERAL = r"(?:0[xX][0-9A-Fa-f]+|\d+)[uUlL]*"


def split_top(text, sep=","):
    """`text` split at the `sep` characters that are outside every bracket."""
    out, depth, cur = [], 0, ""
    for ch in text:
        depth += (ch in "([{") - (ch in ")]}")
        if ch == sep and depth == 0:
            out.append(cur)
            cur = ""
        else:
            cur += ch
    return out + [cur]


def match_open(text, close):
    """Index of the `(` that closes at the `)` at `close`, or -1."""
    depth = 0
    for i in range(close, -1, -1):
        depth += (text[i] == ")") - (text[i] == "(")
        if depth == 0:
            return i
    return -1


def match_close(text, open_):
    """Index of the `)` that matches the `(` at `open_`, or -1."""
    depth = 0
    for i in range(open_, len(text)):
        depth += (text[i] == "(") - (text[i] == ")")
        if depth == 0:
            return i
    return -1


def unwrap(expr):
    """`expr` without the redundant outer parentheses: `((r->f44))` -> `r->f44`; `(a) + (b)` is kept."""
    expr = expr.strip()
    while expr.startswith("(") and match_close(expr, 0) == len(expr) - 1:
        expr = expr[1:-1].strip()
    return expr


def _risk(ty):
    return 2 if ty in SIGNED_T else 1 if ty in NARROW_U else 0


_DECLR = re.compile(r"\s*((?:\*\s*(?:(?:const|volatile)\b\s*)*)*)(?:\(\s*(\w+)\s*\)|(\w+))\s*((?:\[[^\]]*\]\s*)*)(?:=(.*))?", re.S)
_decl_cache = {}


def read_decl(chunk):
    """(type, [(name, stars, is_array, init)]) when `chunk` is a declaration `T a, *b = 0, (c), d[3]` (qualifiers after a `*` any number, redundant parentheses around a
    name), else None. `*` is a declarator boundary. A declarator the pattern does not know (a function pointer) hides only itself."""
    m = re.match(r"\s*((?:(?:" + "|".join(QUALS) + r")\s+)*)([A-Za-z_]\w*)(?:\s+|(?=\()|(?=\*))(.+)$", chunk, re.S)
    if not m or m.group(2) in KEYWORDS:
        return None
    if m.group(3).startswith("(") and not re.match(r"\(\s*\*", m.group(3)) and not _typeish(m.group(2)):
        return None                                          # `T (a), (b) = -1;` is a declaration, `f(x);` is a call
    out = []
    for d in split_top(m.group(3)):
        x = _DECLR.fullmatch(d)
        if x:
            out.append((x.group(2) or x.group(3), x.group(1).count("*"), bool(x.group(4).strip()), x.group(5).strip() if x.group(5) is not None else None))
    return m.group(2), out


def decl_stmts(text):
    """[(type, declarators)] of the parameters and the declaration statements of the normalised function text, in order."""
    out = []
    brace = text.find("{")
    head = text[:brace] if brace >= 0 else text
    pm = re.search(r"\((.*)\)\s*$", head, re.S)
    for prm in split_top(pm.group(1)) if pm else []:
        d = read_decl(prm)
        if d:
            out.append(d)
    for chunk in re.split(r"[;{}]", text[brace + 1:] if brace >= 0 else ""):
        d = read_decl(chunk)
        if d:
            out.append(d)
    return out


def decl_info(func_text):
    """(types, inits) of the function's parameters and locals: name -> declared type name, name -> initializer text.
    Every comma declarator counts (`s16 a, b;`, `s32 n = 1, *p;`); a name declared twice keeps the riskier type."""
    text = normalize(func_text).n
    if text in _decl_cache:
        return _decl_cache[text]
    types, inits = {}, {}
    for ty, ds in decl_stmts(text):
        for name, _, _, init in ds:
            if name not in types or _risk(ty) > _risk(types[name]):
                types[name] = ty
            if init is not None:
                inits.setdefault(name, init)
    _decl_cache[text] = (types, inits)
    return types, inits


def decl_type(func_text, var):
    """The declared type name of `var` in the function text (`T var`, `T *var`, `T a, var`; parameters included), or None."""
    return decl_info(func_text)[0].get(var)


def const_value(expr, func_text):
    """The integer value of the C expression `expr` when it is made of literals and of locals that are initialised once and never written again
    (no second assignment, no ++/--, no address taken), else None."""
    _, inits = decl_info(func_text)
    text = normalize(func_text).n

    def once(n):
        writes = re.findall(r"(?<![\w.>])" + n + r"\s*(?:[-+*/%&|^]|<<|>>)?=(?!=)|(?:\+\+|--)\s*" + n + r"\b|\b" + n + r"\s*(?:\+\+|--)|&\s*" + n + r"\b", text)
        return len(writes) == 1

    def value(e, depth):
        e = re.sub(r"\b((?:0[xX][0-9A-Fa-f]+|\d+))[uUlL]+\b", r"\1", e)
        e = re.sub(CAST, "", e)

        def sub(m):
            n = m.group(0)
            if re.fullmatch(r"0[xX][0-9A-Fa-f]+|\d+", n):
                return n
            if n in inits and depth < 4 and once(n):
                v = value(inits[n], depth + 1)
                if v is not None:
                    return str(v)
            return "?"
        e = re.sub(r"0[xX][0-9A-Fa-f]+|\w+", sub, e)
        if "?" in e or not e.strip() or "**" in e or re.search(r"\d{11,}|<<\s*(?:\d{3,}|0[xX])", e) or not re.fullmatch(r"[0-9xXa-fA-F\s+\-*%&|^~()<>]+", e):
            return None
        try:
            return int(eval(e, {"__builtins__": {}}))
        except Exception:
            return None
    return value(expr, 0)


def operand_type(op, types_of, types):
    """The type name of the lvalue chain `op` (`types_of`: name -> declared type of the function's variables), or None. Falls back to the field name alone
    when the base is unknown and every struct that has it agrees."""
    op = op.strip()
    m = re.match(r"\(\s*\*\s*(\w+)\s*\)(.*)$", op, re.S)
    if m:
        base_t, rest = types_of.get(m.group(1)), m.group(2)
    else:
        m = re.match(r"\(\s*\(\s*(\w+)\s*\*\s*\)\s*\w+\s*\)(.*)$", op, re.S)
        if m:
            base_t, rest = m.group(1), m.group(2)
        else:
            m = re.match(r"\(\s*(\w+)\s*\)(.*)$", op, re.S) or re.match(r"(\w+)(.*)$", op, re.S)
            base_t, rest = types_of.get(m.group(1)), m.group(2)
    members = re.findall(r"(?:->|\.)\s*(\w+)|(\[)", rest)
    ty, last = base_t, None
    for mem, idx in members:
        if idx:
            continue
        last = mem
        st = types.get(ty) if ty else None
        ty = st.get(mem) if st else None
    if not members or all(i for _, i in members):
        return base_t
    if ty:
        return ty
    seen = {st[last] for st in types.values() if last in st}      # base unknown: only when every definition agrees
    return seen.pop() if len(seen) == 1 else None


def parse_operand(expr):
    """([casts, outermost first], lvalue chain) of a shift's left operand text (`(u32)(s32)r->f44`, `((r->f44))`, `((s32)r->f44)`), or None for any other expression."""
    e = unwrap(expr)
    m = re.fullmatch(r"((?:" + CAST + r"\s*)*)(" + CHAIN + r")", e)
    if m:
        return re.findall(r"\(\s*(" + INT_T + r")\s*\)", m.group(1)), m.group(2)
    m = re.match(r"((?:" + CAST + r"\s*)+)(\(.*\))$", e, re.S)
    if m and match_close(m.group(2), 0) == len(m.group(2)) - 1:
        inner = parse_operand(m.group(2))
        if inner:
            return re.findall(r"\(\s*(" + INT_T + r")\s*\)", m.group(1)) + inner[0], inner[1]
    return None


def shift_count(rest):
    """(text, end) of the count that follows a `<<` / `<<=` (`8`, `0x10`, `n`, `(n)`, `(n + 1)`), `?` when it is something else."""
    rest0 = rest
    rest = rest.lstrip()
    if rest.startswith("("):
        k = match_close(rest, 0)
        if k > 0:
            return rest[:k + 1], len(rest0) - len(rest) + k + 1
    m = re.match(r"0[xX][0-9A-Fa-f]+|\w+", rest)
    return (m.group(0), len(rest0) - len(rest) + m.end()) if m else ("?", len(rest0) - len(rest))


def shift_hits(fn, b, types):
    hits = []
    v = normalize(b)
    nb = v.n
    types_of, _ = decl_info(b)
    for m in re.finditer(r"<<(=?)", nb):
        left = nb[:m.start()].rstrip()
        if left.endswith(")"):
            k = match_open(left, len(left) - 1)
            prev = left[:k].rstrip() if k >= 0 else ""
            if k < 0 or (re.search(r"[\w\]]$", prev) and not re.search(r"\b(?:return|case|else|do)$", prev)):
                continue                                                  # a call's result, not a variable
            start, op_expr = k, left[k:]
        else:
            c = re.search(r"(?<![\w.\]>])(" + CHAIN + r")$", left)
            if not c:
                continue
            start, op_expr = c.start(1), c.group(1)
        parsed = parse_operand(op_expr)
        if not parsed:
            continue
        inner_casts, op = parsed
        items, pre = peel_prefix(left[:start])                           # unary `*` / `&` and casts in front of the operand, innermost first
        ty, from_cast = value_type(inner_casts, items, operand_type(op, types_of, types))
        cnt, cnt_end = shift_count(nb[m.end():])
        if op[0].isdigit() or ty in UNSIGNED32 or ty is None:
            continue
        cv = const_value(unwrap(cnt), b) if cnt != "?" else None
        if ty in SIGNED_T or (ty in NARROW_U and (cv is None or cv in (8, 16, 24) or NARROW_U[ty] + cv > 31)):
            where = "a cast to " + ty if from_cast else ty
            cast = "(u32)(s32)" if ty in ("s8", "s16", "short", "char", "sint8", "sint16") else "(u32)"
            opnd = left[len(pre):start] + op_expr
            if all(it[0] in ("*", "cast") and (it[0] == "*" or not it[2]) for it in items):          # `*` and integer casts only: the plain forms
                star = "*" if items and items[0][0] == "*" else ""
                fix = (cast + star + op) if re.fullmatch(r"[\w>.\-\[\]]+", op) else f"{cast}({star}{op})"
            else:
                fix = cast + re.sub(r"\s+", " ", opnd).strip()
            shown = v.disp(len(pre), m.end() + cnt_end)
            hits.append(f"{fn}: `{shown}` shifts a {where} (promoted to signed int: a negative or too large value is undefined behavior): "
                        f"write `{fix} <<{m.group(1)} {cnt}`")
    return hits


def _unary_before(s):
    """True when the operator that ends the text `s` is a prefix operator: nothing, an operator, `(`, `,`, a keyword (`return`) or a cast group in front of it,
    not a word, `]` or the `)` of a call / group (then it is the binary operator)."""
    s = s.rstrip()
    if not s:
        return True
    if s[-1] == ")":
        return _closes_cast(s, len(s) - 1)
    if s[-1] == "]":
        return False
    mm = re.search(r"([A-Za-z_]\w*)$", s)
    return not mm or mm.group(1) in KEYWORDS


def peel_prefix(pre):
    """([item, innermost first], rest) of the unary `*`, `&` and casts at the end of the normal-form text `pre`. An item is ("*",), ("&",) or
    ("cast", type, is_pointer): the operand of a shift is the whole chain `(u32)*(s16 *)&p[2]`, not its last postfix expression."""
    items = []
    while True:
        pre = pre.rstrip()
        if pre.endswith("&&") or not pre or pre[-1] not in "*&)":
            break
        if pre[-1] in "*&":
            if not _unary_before(pre[:-1]):
                break
            items.append((pre[-1],))
            pre = pre[:-1]
            continue
        k = match_open(pre, len(pre) - 1)
        mm = re.fullmatch(r"\(\s*(?:(?:const|volatile)\s+)*([A-Za-z_]\w*)\s*(\**)\s*\)", pre[k:]) if k >= 0 else None
        if not mm or not (mm.group(2) or _typeish(mm.group(1))) or not _unary_before(pre[:k]):          # `(T)`, `(T *)`: a cast, not a call's `(u32)`
            break
        items.append(("cast", mm.group(1) + mm.group(2), bool(mm.group(2))))
        pre = pre[:k]
    return items, pre


def value_type(inner_casts, items, base):
    """(type name of the value the prefix `items` (innermost first) leaves of an operand of type `base`, True when the last step was an integer cast). A pointer
    (`&x`, `(T *)x` not loaded) or an unreadable pointer cast gives None: no verdict."""
    kind, ty, cast = "val", (inner_casts[0] if inner_casts else base), bool(inner_casts)
    for it in items:
        if it[0] == "&":
            kind, cast = "ptr", False
        elif it[0] == "*":
            if kind == "ptr":
                kind = "val"                                   # a loaded value: the pointee type stays
            cast = False
        elif it[2]:
            kind, ty, cast = ("ptr", it[1].rstrip("*"), False) if it[1].count("*") == 1 else ("ptr", None, False)
        else:
            kind, ty, cast = "val", it[1], True
    return (ty if kind == "val" else None), cast





def handed_over(pre):
    """True when the normal-form text `pre` before a `(T *)Player_work` cast ends in `,` or in the `(` of a call: a word (`f(`), an index (`tbl[i](`), a dereference or a
    conditional (`(*g)(`, `(*get_cb())(`, `(c ? g : h)(`); not a cast group `(T)(`, not `if (` / `while (` / `return (` / `sizeof (` / `case (`."""
    pre = pre.rstrip()
    if pre.endswith(","):
        return True
    if not pre.endswith("("):
        return False
    q = pre[:-1].rstrip()
    if re.search(r"\b(?:if|while|for|switch|return|sizeof|case)$", q):
        return False
    if q.endswith("]") or re.search(r"\w$", q):
        return True
    return q.endswith(")") and not _closes_cast(q, len(q) - 1)


def pw_hits(fn, b, pw):
    """Check 4b: Player_work reached through a byte pointer or an offset at a place plwork.h names, instead of a `PL_WORK` view.
    Offsets and indices may be any expression: a constant one (literals, locals initialised once) is looked up in plwork.h, any other is refused unless tagged."""
    hits = []
    raw = b
    v = normalize(b)                                         # `(Player_work)`, `((u8 *)Player_work)`, `(pl)[n]`, `g (..)` are in their plain form here
    nb = v.n
    lines = raw.splitlines()

    def line_of(i):
        return v.line(i)

    def tagged(i):
        """The tag sits on a line of the statement (from the access to its `;`), or on a comment line right above it."""
        n, e = line_of(i), line_of(max(nb.find(";", i), i))
        return any("PS1-layout" in lines[k] for k in range(n, min(e, len(lines) - 1) + 1)) or \
            bool(n and "PS1-layout" in lines[n - 1] and lines[n - 1].lstrip().startswith(("/*", "//")))

    def cover(off):
        for o, sz, name in pw:
            if o <= off < o + sz:
                return name
        return None

    def flag(off, i, what):
        if off is None:
            if not tagged(i):
                hits.append(f"{fn}: `{what}` reaches Player_work at an offset the lint cannot evaluate: use the `PL_WORK` view (`PL_WORK *pl = (PL_WORK *)Player_work;` and its "
                            "named fields), or a constant offset, or tag the line `/* PS1-layout */`")
            return
        name = cover(off)
        if name:
            hits.append(f"{fn}: `{what}` reaches Player_work + 0x{off:X}, the field `{name}` of PL_WORK: use `PL_WORK *pl = (PL_WORK *)Player_work;` and `pl->{name}` "
                        "(plwork.h: never spell a named field as `Player_work + n`)")
        elif not tagged(i):
            hits.append(f"{fn}: `{what}` reaches Player_work + 0x{off:X}, which plwork.h does not name: add the field to PL_WORK, or tag the line `/* PS1-layout */`")

    def expr_end(text, i):
        """End of the expression that starts at `i`: the first `, ; ) ] }` outside every bracket."""
        depth = 0
        while i < len(text):
            c = text[i]
            if c in "([{":
                depth += 1
            elif c in ")]}":
                if depth == 0:
                    break
                depth -= 1
            elif c in ",;" and depth == 0:
                break
            i += 1
        return i

    def tail(i):
        """(offset-or-None, end, text) when `Player_work` ending at `i` is followed by `[idx]` or `+ off` (possibly after the `)` of a cast group), else None."""
        j = i
        while j < len(nb) and nb[j] in " \t\n":
            j += 1
        if j < len(nb) and nb[j] == ")":                 # `((u8 *)Player_work)[0x14]`, not a call's closing paren `g(Player_work) + 4`
            k = match_open(nb, j)
            pre = nb[:k].rstrip() if k >= 0 else "g"
            if re.search(r"\w$", pre) and not re.search(r"\b(?:return|case|else|do|sizeof)$", pre):
                return None
            j += 1
            while j < len(nb) and nb[j] in " \t\n":
                j += 1
        if j < len(nb) and nb[j] == "[":
            end = expr_end(nb, j + 1)
            return const_value(nb[j + 1:end], raw), end + 1, nb[j:end + 1]
        if nb.startswith("+", j) and not nb.startswith("++", j) and not nb.startswith("+=", j):
            end = expr_end(nb, j + 1)
            return const_value(nb[j + 1:end], raw), end, nb[j:end]
        return None

    # HARDHAND5-Q1 (a): the named byte access needs a constant within one PL_WORK.
    # Evaluate without local initializers, even for a local assigned only once.
    for m in re.finditer(r"\bPLW_U8\s*\(", nb):
        end = expr_end(nb, m.end())
        off = const_value(nb[m.end():end], "")
        if off is None or not 0 <= off < 0x5F4:
            hits.append(f"{fn}: PLW_U8 requires a constant Player_work offset in 0..0x5F3")

    for m in re.finditer(r"(?P<cast>\(\s*(?P<T>\w+)\s*\*\s*\)\s*)?\bPlayer_work\b", nb):
        cast_t = m.group("T")
        t = tail(m.end())
        if cast_t == "PL_WORK" and t is None:
            continue
        if t is not None:
            flag(t[0], m.start(), v.disp(m.start(), t[1]))
        elif cast_t:
            if not handed_over(nb[:m.start()]):                 # `f(.., (u8 *)Player_work)`, `(*g)((u8 *)Player_work)`, `tbl[i]((u8 *)Player_work)` hand the record over: not an access
                flag(0, m.start(), v.disp(m.start(), m.end()))
    # aliases, one per declarator (a `,` ends the initializer as a `;` does): `T *pl = (T2 *)Player_work [+ K];` / `pl = Player_work;` with T not PL_WORK
    for m in re.finditer(r"(?:(?P<T>\w+)\s*\*\s*)?\b(?P<v>[a-z_]\w*)\s*=\s*(?:\(\s*)*(?:\(\s*\w+\s*\*\s*\)\s*)?(?:\(\s*)*Player_work\b(?:\s*\+\s*(?P<off>[^;]+?))?(?:\s*\))*\s*(?=[;,])", nb):
        var, t = m.group("v"), m.group("T") or decl_type(raw, m.group("v"))
        if t == "PL_WORK":
            continue
        base = const_value(m.group("off"), raw) if m.group("off") else 0
        for u in re.finditer(r"(?<![\w.>])" + var + r"\s*(?:->|\.)\s*(\w+)", nb[m.end():]):          # a typed view of the record other than PL_WORK
            hits.append(f"{fn}: `{u.group(0).strip()}` reaches Player_work (`{var} = Player_work`) through a `{t or 'non-PL_WORK'}` view: use "
                        f"`PL_WORK *{var} = (PL_WORK *)Player_work` and its named fields (plwork.h)")
        for u in re.finditer(r"\b" + var + r"\s*\[|\b" + var + r"\s*\+(?![+=])|(?<![\w)\]])\*\s*" + var + r"\b(?!\s*[\[+])", nb[m.end():]):
            at, text = m.end() + u.start(), u.group(0).strip()
            if text.endswith("["):
                end = expr_end(nb, at + len(u.group(0)))
                off, text = const_value(nb[at + len(u.group(0)):end], raw), v.disp(at, end + 1)
            elif text.endswith("+"):
                end = expr_end(nb, at + len(u.group(0)))
                off, text = const_value(nb[at + len(u.group(0)):end], raw), v.disp(at, end)
            else:
                off = 0
            flag(None if base is None or off is None else base + off, at, re.sub(r"\s+", " ", text) + f"  [{var} = Player_work]")
    return hits

BODY = re.compile(r"^[A-Za-z][^;{}\n]*\b(?!(?:if|for|while|switch|return|sizeof|else|do)\b)([A-Za-z_]\w*)\([^;{}]*\)\s*\{(?:[^\n]*\}[ \t]*(?:/\*[^\n]*?\*/[ \t]*|//[^\n]*)?$|.*?^\})", re.M | re.S)


# ---- run 10 (m7-swarm10-fix r1): byte-offset views of a record through a byte pointer (check 8, broadened) ----
BYTE_T = r"(?:u8|s8|char|uint8|sint8)"
CONST_N = r"(?:0[xX][0-9A-Fa-f]+|\d+)"
# (r3, m7-headers17) the operand of the byte cast may be wrapped in parentheses and in further pointer casts, any depth: `(u8 *)((StgRec *)h) + 0x44`,
# `((u8 *)((StgRec *)h))[6]`, `(u8 *)(((Rec *)(h))) + 4`, `(u8 *)PS1_P(u8, x) + 0x26` (a PS1_P view is a record too); the old patterns took one optional parenthesis and no inner cast
_OPD = r"(?:\(\s*)*(?:\(\s*(?:(?:const|volatile)\s+)*\w+\s*\*+\s*\)\s*(?:\(\s*)*)*((?:PS1_P|PS1_FN)\s*\((?:[^()]|\([^()]*\))*\)|[A-Za-z_]\w*(?:\s*(?:->|\.)\s*[A-Za-z_]\w*)*)(?:\s*\))*"
VIEW_RE = [          # (what, pattern): `NAME` is group 1, the constant group 2
    ("(u8 *)NAME + CONST", re.compile(r"\(\s*" + BYTE_T + r"\s*\*\s*\)\s*" + _OPD + r"\s*\+\s*(" + CONST_N + r")\b")),
    ("((u8 *)NAME)[CONST]", re.compile(r"\(\s*\(\s*" + BYTE_T + r"\s*\*\s*\)\s*" + _OPD + r"\s*\)\s*\[\s*(" + CONST_N + r")\s*\]")),
]


CAST_PTR = r"(?:\(\s*(?:(?:const|volatile)\s+)*\w+\s*\*+\s*\)\s*)"            # `(u8 *)`, `(StgRec *)`
STRING_SEARCH = r"(?:strr?chr|strstr|strpbrk)"                             # libc searches that return a cursor into their first argument


def close_paren(text, i):
    """The index of the parenthesis that closes the one at TEXT[I], or -1."""
    depth = 0
    for j in range(i, len(text)):
        depth += (text[j] == "(") - (text[j] == ")")
        if depth == 0:
            return j
    return -1


# The record of a byte pointer that points into plain bytes, not into a record, where its declaration cannot show it:
# `/* byte buffer NAME[, NAME]: REASON */` in the function or in the comment lines right above it (m7-hooklint20a).
BUFFER_MARK = re.compile(r"/\*\s*byte buffer\b([^:*]*)(:?)((?:(?!\*/).)*)\*/", re.S)


def buffer_marks(raw):
    """[(offset, names, reason)] of the byte buffer marks in RAW; no names or an empty reason: a mark that records nothing."""
    out = []
    for m in BUFFER_MARK.finditer(raw):
        names = [n.strip() for n in m.group(1).split(",")]
        good = m.group(2) and all(re.fullmatch(r"[A-Za-z_]\w*", n) for n in names)
        out.append((m.start(), names if good else [], m.group(3).strip()))
    return out


def function_texts(text):
    """[(start, end, code)] of TEXT's functions: `start` is that of the comment lines right above, `code` has no comments."""
    import filecut
    stripped = strip_comments(text)
    if len(stripped) != len(text):
        raise ValueError("strip_comments moved the text")
    out = []
    for m in BODY.finditer(stripped):
        above = filecut.COMMENTS_ABOVE.search(text[:m.start()])
        out.append((above.start() if above else m.start(), m.end(), m.group(0)))
    return out


PS1_SOURCE = re.compile(r"\b(?:PS1_P|SCRATCHPAD)\b")
PLAIN_TYPES = ("void", "uint8_t", "int8_t", "char", "u8", "s8", "uint8", "sint8")

# ---- what a byte buffer mark may record (m7-hooklint20afix1) ----
# The rule is a list of what is allowed, and everything else is refused with its reason. A value of the marked pointer, and of every byte
# pointer it is copied from, is one of: a local array or scalar (`&x`) of a plain type; a byte array the file defines; NULL or a string; a byte or
# `void` pointer parameter; the value of a member that is itself a byte or `void` pointer; a call's result, unless the callee is a macro or
# declared to return another pointer. Casts, `+ n`, `&a[i]`, `?:`, `,` and `=` between them are read. A type is plain when it is a C scalar, or a typedef that
# every definition in the file, include/ and the headers of src/ resolves to one. Three things only the mark's reason answers for: what a caller
# passes, what an unseen callee returns, and what a member of a library's record (one no header of the project defines) holds.
C_SCALARS = {"char", "short", "int", "long", "signed", "unsigned", "float", "double", "_Bool"}
KNOWN_TYPES = {**dict.fromkeys(("u8", "s8", "uint8", "sint8", "uint8_t", "int8_t"), "byte"), "void": "void",
               **dict.fromkeys(("u16", "s16", "u32", "s32", "uint16", "sint16", "uint32", "sint32", "uint16_t", "int16_t", "uint32_t", "int32_t",
                                "uint64_t", "int64_t", "uintptr_t", "intptr_t", "size_t", "ptrdiff_t", "bool"), "scalar")}
NOT_DECLARING = {"return", "goto", "case", "default", "if", "while", "switch", "break", "continue", "sizeof", "else", "do", "for"}
LIBRARY = "a library's record"
AS_RECORD = "tag the view `/* PS1-layout */`"


class Decl:
    """One declaration of a name: its type as written without qualifiers (None: a form `read_names` cannot read), stars, array dimensions, initialiser;
    `const`: what stands before the stars is const."""

    def __init__(self, type_, stars=0, dims=0, init=None, param=False, const=False):
        self.type, self.stars, self.dims, self.init, self.param, self.const = type_, stars, dims, init, param, const

    def __str__(self):
        return (self.type or "?") + (" " + "*" * self.stars if self.stars else "")


_unnamed = itertools.count()


def fold_braces(text, records):
    """TEXT (no comments, strings blanked) without preprocessor lines and attributes, each `struct T { ... }` as `struct T` (without a tag: a made-up one) with its
    body added to `records`, and each `= { ... }` as the name `__braces`."""
    text = re.sub(r"^[ \t]*#(?:[^\n]*\\\n)*[^\n]*", "", text, flags=re.M)
    while True:
        m = re.search(r"\b__attribute__\s*\(", text)
        close = close_paren(text, m.end() - 1) if m else -1
        if close < 0:
            break
        text = text[:m.start()] + " " + text[close + 1:]
    while True:
        m = re.search(r"=\s*\{", text)
        close = _bclose(text, m.end() - 1) if m else -1
        if close < 0:
            break
        text = text[:m.start()] + "= __braces" + text[close + 1:]
    while True:
        m = re.search(r"\b(struct|union|enum)\b(\s+\w+)?\s*\{([^{}]*)\}", text)
        if not m:
            return text
        name = f"{m.group(1)} {(m.group(2) or f' __unnamed{next(_unnamed)}').strip()}"
        records.setdefault(name, []).append(m.group(3))
        text = text[:m.start()] + name + " " + text[m.end():]


def read_names(chunk, is_type=lambda word: False, param=False):
    """{name: Decl} of one declaration statement or parameter; {} when CHUNK is none. A declarator this cannot read gives its name a
    Decl without a type. `extern` stays in the type: what it names lies elsewhere. `is_type` settles `T (x);`, a declaration or a call."""
    chunk = re.sub(r"\b(?:restrict|__restrict)\b", " ", chunk)
    m = re.match(r"\s*((?:[A-Za-z_]\w*\s*)+)(.*)$", chunk, re.S)
    if not m:
        return {}
    words, rest = m.group(1).split(), m.group(2)
    if words[0] in NOT_DECLARING:
        return {}
    if rest.startswith("(") and len(words) == 1:
        inner = close_paren(rest, 0)
        after = rest[inner + 1:].strip() if inner >= 0 else ""
        if not is_type(words[0]) and not (re.match(r"\(\s*[\w*\s]+\)", rest) and after[:1] in ("[", "(", "=", ",")):
            return {}
    elif not rest.startswith(("*", "(")):
        rest = words.pop() + rest
    elif re.match(r"\((?!\s*\*)", rest) and not (words[-1] in C_SCALARS or words[-1] in KNOWN_TYPES or words[-2] in ("struct", "union", "enum")
                                                 or set(words[:-1]) <= {*QUALS, "typedef"}):
        rest = words.pop() + rest                               # `void Fn(u8 *)` declares Fn, not a `u8`
    const = "const" in words
    words = [w for w in words if w == "extern" or w not in QUALS and w not in ("inline", "__inline", "__inline__", "__extension__", "typedef")]
    if not words:
        return {}
    ty, out = " ".join(words), {}
    for d in split_top(rest):
        x = _DECLR.fullmatch(d)
        if x:
            stars, dims = x.group(1).count("*"), x.group(4).count("[")
            if param and dims:                                  # an array parameter is a pointer to what the caller has
                stars, dims = stars + 1, dims - 1
            out[x.group(2) or x.group(3)] = Decl(ty, stars, dims, x.group(5), param, const)
        else:
            names = [w for w in re.findall(r"[A-Za-z_]\w*", split_top(d, "=")[0]) if w not in QUALS]
            for name in names if names and names[0].startswith("__") else names[:1]:
                out[name] = Decl(None, param=param)
    return out


def function_names(code, is_type=lambda word: False):
    """({name: [Decl]}, the body as `fold_braces` leaves it) of the function CODE: parameters and locals."""
    records = {}
    text = re.sub(r"\bfor\s*\(", ";", fold_braces(blank_noncode(code), records))
    brace = text.find("{")
    head, body = text[:brace], text[brace + 1:]
    params = re.search(r"\((.*)\)\s*$", head, re.S)
    out = {}
    for chunk, param in [(c, True) for c in split_top(params.group(1))] * bool(params) + [(c, False) for c in re.split(r"[;{}]", body)]:
        for name, d in read_names(chunk, is_type, param).items():
            out.setdefault(name, []).append(d)
    return out, body


class Declared:
    """The typedefs, records, macros (with the words of each replacement that are no parameter of it), prototypes and file-level variables
    of some C texts, each name with every definition found; `tails`: the words after a `}` that closes no function and no record it could read."""

    def __init__(self, texts):
        self.types, self.records, self.macros, self.returns, self.vars, self.tails = {}, {}, {}, {}, {}, set()
        for text in texts:
            text = strip_comments(fieldmacros.expand(text))
            for m in re.finditer(r"^[ \t]*#[ \t]*define[ \t]+(\w+)(\([^)]*\))?((?:[^\n\\]|\\[^\n]|\\\n)*)", text, re.M):
                self.macros.setdefault(m.group(1), set()).update(set(re.findall(r"[A-Za-z_]\w*", m.group(3))) - set(re.findall(r"\w+", m.group(2) or "")))
            text = fold_braces(blank_noncode(text), self.records)
            for m in re.finditer(r"\btypedef\b([^;]*);", text):
                names = read_names(m.group(1), lambda word: True)
                for name in names or re.findall(r"\w+", m.group(1)):
                    self.types.setdefault(name, []).append(names.get(name) or Decl(None))
            for m in re.finditer(r"(?:^|(?<=[;}]))[ \t]*((?:[A-Za-z_]\w*[ \t\n]+)*[A-Za-z_]\w*[\s*]+)(\w+)\s*\(", text, re.M):
                words = [w for w in m.group(1).replace("*", " ").split() if w not in QUALS and w not in ("inline", "__inline", "__inline__")]
                if words and not NOT_DECLARING & set(words) and words[0] != "typedef":
                    self.returns.setdefault(m.group(2), []).append(Decl(" ".join(words), m.group(1).count("*")))
            for m in re.finditer(r"\}([^;{}()=]*);", text):
                self.tails |= set(re.findall(r"\w+", m.group(1)))
            flat = None
            while flat != text:                                 # the function bodies go
                flat, text = text, re.sub(r"\{[^{}]*\}", ";", text)
            for chunk in text.split(";"):
                if not re.match(r"\s*typedef\b", chunk):
                    for name, d in read_names(re.sub(r"\bextern\b", " ", chunk)).items():
                        self.vars.setdefault(name, []).append(d)


_project_cache = {}


def project_declared():
    """`Declared` of include/ and of the headers of src/ under the tree the lint reads (`_root`), and the names of those headers."""
    root = os.path.realpath(_root())
    if root not in _project_cache:
        paths = sorted(os.path.join(at, f) for d in ("include", "src") for at, _, files in os.walk(os.path.join(root, d)) for f in files if f.endswith(".h"))
        _project_cache[root] = Declared(open(p, encoding="utf-8", errors="replace").read() for p in paths), {os.path.basename(p) for p in paths}
    return _project_cache[root]


class SourceTypes:
    """What the names of a C file mean: its own definitions together with the project's. A name with several definitions is plain only if all are."""

    def __init__(self, text):
        self.own, (self.project, self.headers) = Declared([text]), project_declared()
        self.unread = sorted(h for h in re.findall(r'^[ \t]*#[ \t]*include[ \t]+"([^"]+)"', strip_comments(text), re.M)
                             if os.path.basename(h) not in self.headers)

    def every(self, table, name):
        return getattr(self.own, table).get(name, []) + getattr(self.project, table).get(name, [])

    def macro(self, name):
        return name in self.own.macros or name in self.project.macros

    def macro_reaches(self, macro, name):
        """True when the replacement of MACRO, or of a macro it uses, holds NAME itself: `#define NEXT (p = rec)`."""
        seen, todo = set(), [macro]
        while todo:
            word = todo.pop()
            if word not in seen:
                seen.add(word)
                words = self.own.macros.get(word, set()) | self.project.macros.get(word, set())
                if name in words:
                    return True
                todo += words
        return False

    def is_type(self, word):
        return word in KNOWN_TYPES or word in C_SCALARS or bool(self.every("types", word))

    def plain(self, ty, seen=()):
        """'byte', 'scalar' or 'void' for a type that is proven to be one, else None."""
        words = (ty or "").split()
        if words and set(words) <= C_SCALARS:
            return "byte" if "char" in words else "scalar"
        if len(words) != 1 or ty in seen or self.macro(ty):
            return None
        defs = self.every("types", ty)
        if not defs:
            return KNOWN_TYPES.get(ty)
        kinds = {None if d.stars or d.dims else self.plain(d.type, (*seen, ty)) for d in defs}
        return kinds.pop() if len(kinds) == 1 else None

    def member(self, ty, name, seen=()):
        """[Decl] of the member NAME in every record TY can be; None for a library's record (no text of the project defines TY); [] when this
        cannot tell: a definition it does not read, no such member, or a header of the file it has not seen."""
        if ty == LIBRARY:
            return None
        if ty is None or ty in seen or self.macro(ty) or self.plain(ty):
            return []
        results = []
        for body in self.every("records", ty):
            got, todo = [], [body]
            while todo:
                for chunk in todo.pop().split(";"):
                    names = read_names(chunk, self.is_type)
                    if name in names:
                        got.append(names[name])
                    if re.fullmatch(r"\s*(?:struct|union) __unnamed\d+\s*", chunk):      # an unnamed struct or union: its members are this record's
                        todo += self.every("records", " ".join(chunk.split()))
            results.append(got)
        results += [[] if d.stars or d.dims else self.member(d.type, name, (*seen, ty)) for d in self.every("types", ty)]
        if results and all(results):
            return [d for got in results for d in got]
        if any(got is not None for got in results) or self.unread or ty.split()[-1] in self.own.tails | self.project.tails:
            return []
        return None


class MarkSource:
    """Why the values of one marked byte pointer are not proven plain bytes: `run()` gives the first reason, or None."""

    def __init__(self, code, name, buffers, types):
        self.name, self.buffers, self.types = name, buffers, types
        self.names, self.body = function_names(code, types.is_type)
        self.seen, self.todo = set(), [name]

    def run(self):
        while self.todo:
            name = self.todo.pop()
            if name not in self.seen:
                self.seen.add(name)
                why = self.pointer(name)
                if why:
                    return why
        return None

    def one_copy_of(self, roots):
        """True when the pointer is a copy of one of ROOTS for good: declared once, by an initialiser that is ROOT, `ROOT + n` or `&ROOT[i]` (casts and
        parentheses allowed) and holds nothing but proven plain bytes; no other place writes it (`p++` is a write too) or takes its address."""
        decls = self.names.get(self.name, [])
        if len(decls) != 1 or decls[0].param or decls[0].init is None:
            return False
        places = [how for how, _ in pointer_places(self.name, self.body) if how not in ("*", "&[")]
        word = r"(?<![\w.])(?<!->)" + self.name + r"\b"
        if len(places) != 1 or re.search(r"(?:\+\+|--)[\s(]*" + word + "|" + word + r"[\s)]*(?:\+\+|--)", self.body):
            return False
        try:
            e = Parser(decls[0].init).parse()
        except PErr:
            return False
        while e.k in ("cast", "bin", "un"):
            if e.k == "un" and (e.v != "&" or e.kids[0].k != "idx"):
                return False
            e = e.kids[0].kids[0] if e.k == "un" else e.kids[0]
        return e.k == "id" and e.v in roots and self.run() is None

    def pointer(self, name):
        """The reason in the values of the byte pointer NAME: its initialisers, its assignments and what else can set it."""
        decls = [d for d in self.names[name] if d.stars or not d.dims]
        if not decls:
            return None                                         # an array is its own storage: nothing can set it to another object
        if UNREADABLE.search(self.body):
            return f"but this function has `typeof` or `asm` in it: this check cannot tell what sets `{name}`"
        for m in re.finditer(r"\b([A-Za-z_]\w*)\b\s*(\()?", self.body):
            if not self.types.macro(m.group(1)):
                continue
            if m.group(2) and name in map(unwrap, split_top(self.body[m.end():close_paren(self.body, m.end() - 1)])):
                return f"but the macro `{m.group(1)}` takes `{name}` and may set it: this check cannot follow that"
            if self.types.macro_reaches(m.group(1), name):
                return f"but the macro `{m.group(1)}` names `{name}` and may set it: this check cannot follow that"
        values = [("=", d.init) for d in decls if d.init is not None]
        for how, value in pointer_places(name, self.body):
            if how == "&":
                return f"but `&{name}` lets something else set the pointer: this check cannot follow that"
            if how == UNREAD:
                return self.unknown(value)
            if how in ("=", "+=", "-="):                        # "*", "*?": a stored byte, or a declarator, whose initialiser is in `decls`; "&[": a byte's address
                values.append((how, value))
        if not any(how == "=" for how, _ in values) and not all(d.param for d in decls):
            return f"but no value of `{name}` is shown"
        for how, value in values:
            why = self.value(how, value)
            if why:
                return why
        return None

    def text_member(self, value):
        """True when VALUE is a member that every definition of its record declares `const char *`: a pointer to text, not bytes of the record."""
        try:
            e = Parser(value).parse()
        except PErr:
            return False
        decls = self.types.member(self.record_of(e.kids[0]), e.v[1]) if e.k == "mem" else None
        return bool(decls) and all(d.type == "char" and d.const and d.stars == 1 and not d.dims for d in decls)

    def value(self, op, text):
        """The reason in TEXT, the source text after an assignment to a byte pointer, up to its first top-level comma or the bracket that ends it."""
        text, depth = split_top(text)[0], 0
        for i, ch in enumerate(text):
            depth += (ch in "([") - (ch in ")]")
            if depth < 0:
                text = text[:i]
                break
        if PS1_SOURCE.search(text):
            return f"which holds PS1 memory: {AS_RECORD}"
        try:
            tree = Parser(text).parse()
        except PErr:
            return self.unknown(text)
        return self.offset(tree, op == "-=") if op != "=" else self.source(tree, text)

    @staticmethod
    def unknown(text):
        return f"but `{' '.join(text.split())}` is not proven to be plain bytes: this check does not know the form"

    def source(self, e, text):
        """The reason why the pointer expression E is not one of the allowed sources, or None."""
        shown = text[e.s:e.e].strip()
        if e.k == "id":
            return self.name_source(e.v)
        if e.k == "str" and e.v.startswith('"') or e.k == "num" and re.fullmatch(r"0[xX]?0*[uUlL]*", e.v):
            return None
        if e.k == "cast":
            ty, stars = e.v
            if stars != 1 or not self.types.plain(ty):
                return f"which is cast through `{ty} {'*' * stars}`: {AS_RECORD}" if stars else self.unknown(shown)
            return self.source(e.kids[0], text)
        if e.k == "cond":
            return self.source(e.kids[1], text) or self.source(e.kids[2], text)
        if e.k == "comma" or e.k == "assign" and e.v == "=":
            return self.source(e.kids[1], text)
        if e.k == "bin" and e.v in ("+", "-"):
            return self.source(e.kids[0], text) or self.offset(e.kids[1], e.v == "-")
        if e.k == "post" or e.k == "un" and e.v in ("++", "--"):
            return self.source(e.kids[0], text)
        if e.k == "un" and e.v == "&":
            return self.address(e.kids[0], text, shown)
        if e.k == "idx" and self.dims_left(e) > 0:              # `rows[i]` of `u8 rows[4][8]` is an array again
            return self.offset(e.kids[1])
        if e.k == "mem":
            return self.member_source(e, shown)
        if e.k == "call":
            return self.call_source(e, shown)
        return self.unknown(shown)

    def name_source(self, name, address=False):
        """The reason why the name (or, with ADDRESS, `&name`) is no plain source; a byte pointer is followed to its own values."""
        if name not in self.names:
            if name in self.buffers and not self.types.macro(name) or name == "NULL" and not address:
                return None
            return f"which points into the global `{name}`, a record as far as this function shows: {AS_RECORD}"
        for d in self.names[name]:
            kind = self.types.plain(d.type)
            if d.type is None:
                return f"but this check cannot read the declaration of `{name}`"
            if not kind:
                return f"which points into `{name}`, and its type `{d}` is not proven to be plain bytes: {AS_RECORD}"
            if d.stars == 0 and kind != "void" and (d.dims or address):
                continue
            if d.stars == 1 and not d.dims and kind != "scalar" and not address:
                self.todo.append(name)
                continue
            return f"but its source `{name}` (`{d}{'[]' * d.dims}`) is no plain array, scalar address or byte pointer: {AS_RECORD}"
        return None

    def dims_left(self, e):
        """The array dimensions the subscripts of E leave of a local array (`a[1]` of `u8 a[4][8]`: 1), 0 for anything else."""
        used = 0
        while e.k == "idx":
            e, used = e.kids[0], used + 1
        decls = self.names.get(e.v, []) if e.k == "id" else []
        if not decls or any(d.stars or self.types.plain(d.type) in (None, "void") for d in decls):
            return 0
        return max(0, min(d.dims for d in decls) - used)

    def address(self, e, text, shown):
        """The reason why `&E` is no plain source, or None."""
        if e.k == "id":
            return self.name_source(e.v, address=True)
        if e.k == "un" and e.v == "*":
            return self.source(e.kids[0], text)
        if e.k == "idx":                                        # `&a[i]` is `a + i`
            return self.source(e.kids[0], text) or self.offset(e.kids[1])
        if e.k == "mem":
            return f"which points into the record of `{shown.lstrip('& ')}`: {AS_RECORD}"
        return self.unknown(shown)

    def record_of(self, e):
        """The type name of the record (or pointer to one) the expression E is; None when this check cannot tell."""
        if e.k == "id":
            decls = self.names.get(e.v) or self.types.own.vars.get(e.v) or self.types.project.vars.get(e.v)
        elif e.k == "mem":
            decls = self.types.member(self.record_of(e.kids[0]), e.v[1])
            if decls is None:
                return LIBRARY
        elif e.k in ("idx", "un") and (e.k == "idx" or e.v == "*"):
            return self.record_of(e.kids[0])
        elif e.k == "cast" and e.v[1] == 1:
            return e.v[0]
        else:
            return None
        return decls[0].type if decls and len({d.type for d in decls}) == 1 else None

    def member_source(self, e, shown):
        """A member's value: a byte or `void` pointer loaded from a record. An array or a record inside the record is the record's own bytes."""
        decls = self.types.member(self.record_of(e.kids[0]), e.v[1])
        if decls is None:
            return None                                         # a library's record: the mark's reason says what the member holds
        if not decls:
            return f"but this check cannot read what the member `{shown}` is"
        for d in decls:
            if d.stars == 0:
                return f"which points into the record of `{shown}`: {AS_RECORD}"
            if d.stars != 1 or d.dims or self.types.plain(d.type) not in ("byte", "void"):
                return f"which is a cast of the member `{shown}`, a `{d}{'[]' * d.dims}`: {AS_RECORD}"
        return None

    def call_source(self, e, shown):
        callee = e.kids[0]
        if callee.k != "id" or callee.v in self.names:
            return self.unknown(shown)
        if self.types.macro(callee.v):
            return f"but `{callee.v}` is a macro: this check does not see what it gives"
        for d in self.types.every("returns", callee.v):
            if d.stars != 1 or self.types.plain(d.type) not in ("byte", "void"):
                return f"which is a cast of what `{callee.v}` returns, a `{d}`: {AS_RECORD}"
        return None

    def offset(self, e, minus=False):
        """The reason why adding E (with MINUS: subtracting it) could leave the buffer for another object, `buf + ((u8 *)rec - buf)`: a pointer in it.
        A loaded value, a call's result and an integer count as an offset inside the buffer."""
        if e.k in ("num", "sizeof", "idx", "mem", "call") or e.k == "str" and e.v.startswith("'") or e.k == "un" and e.v == "*":
            return None
        if e.k == "id":
            decls = self.names.get(e.v)
            if decls and all(d.type and not d.stars and not d.dims for d in decls) or not decls and e.v not in self.buffers and (not minus or e.v.isupper()):
                return None
        elif e.k == "cast" and not e.v[1] or e.k == "post" or e.k == "un" and e.v != "&":
            return self.offset(e.kids[0], minus or e.v == "-")
        elif e.k == "cond":
            return self.offset(e.kids[1], minus) or self.offset(e.kids[2], minus)
        elif e.k == "bin":
            if e.v in ("==", "!=", "<", ">", "<=", ">=", "&&", "||"):
                return None
            return self.offset(e.kids[0], minus or e.v == "-") or self.offset(e.kids[1], minus or e.v == "-")
        return "but this check cannot tell that the offset added to it is a plain number, not the way to another object"


def file_byte_arrays(stripped):
    """The byte arrays a file itself defines, whatever their qualifiers: an `extern` one may be a game record."""
    return set(re.findall(r"^(?:(?:static|const|volatile)\s+)*" + BYTE_T + r"\s+(?:const\s+)?(\w+)\s*\[", stripped, re.M))


def declared_kinds(code):
    """{name: [(type, stars, is array)]} of every declaration of the function CODE, a `for (T *p = ...` and `struct T *p` included."""
    text = re.sub(r"\b(?:struct|union|enum)\s+(?=\w)", "", re.sub(r"\bfor\s*\(", ";", normalize(code).n))
    out = {}
    for ty, ds in decl_stmts(text):
        for name, stars, is_array, _ in ds:
            out.setdefault(name, []).append((ty, stars, is_array))
    return out


def mark_problem(code, name, buffers, types):
    """Why a byte buffer mark in the function CODE (no comments) cannot record NAME, or None: no byte pointer or byte array, two declarations of
    that name (the mark would cover both), or a value that is not proven plain bytes (`MarkSource`). `buffers`: the file's own byte arrays; `types`: its
    `SourceTypes`."""
    pointers, plain = byte_pointer_info(code)
    source = MarkSource(code, name, buffers, types)
    decls = source.names.get(name, [])
    if name not in pointers and name not in plain \
            or not any(d.type is None or d.stars + bool(d.dims) == 1 and types.plain(d.type) == "byte" for d in decls):
        return "which this function does not declare as a byte pointer"
    if len(decls) > 1:
        return "which this function declares more than once: give the buffer a name of its own"
    return source.name_source(name) or source.run()


def marked_buffers(text):
    """{end of a function in TEXT: the names its marks record}. A mark `mark_problem` rejects covers nothing."""
    if not BUFFER_MARK.search(text):
        return {}
    buffers, types = file_byte_arrays(strip_comments(text)), SourceTypes(text)
    return {end: {n for _, names, why in buffer_marks(text[start:end]) if why for n in names if mark_problem(code, n, buffers, types) is None}
            for start, end, code in function_texts(text)}


def shown_bytes(new, line, name):
    """True when NAME, on the line index LINE of NEW, is a byte array of its function or a pointer that function's mark records."""
    at = sum(len(l) + 1 for l in new.split("\n")[:line])
    marked = marked_buffers(new)
    for start, end, code in function_texts(new):
        if start <= at < end:
            decls = declared_kinds(code).get(name, ())
            return name in marked.get(end, ()) or bool(decls) and all(is_array and not stars and ty in PLAIN_TYPES for ty, stars, is_array in decls)
    return False


def buffer_mark_hits(new, added_idx):
    """(line number, problem) of every added mark that records nothing: no name, no reason, or a `mark_problem`."""
    out, marks = [], buffer_marks(new)
    functions = function_texts(new) if marks else []
    buffers, types = (file_byte_arrays(strip_comments(new)), SourceTypes(new)) if marks else ((), None)
    for at, names, why in marks:
        line = new.count("\n", 0, at)
        if line not in added_idx:
            continue
        code = next((c for start, end, c in functions if start <= at < end), None)
        if not names or not why:
            out.append((line + 1, "a byte buffer mark needs names and a reason: `/* byte buffer NAME[, NAME]: REASON */`"))
        elif code is None:
            out.append((line + 1, "a byte buffer mark outside a function (or not right above one) records nothing"))
        for n in names if why and code is not None else ():
            problem = mark_problem(code, n, buffers, types)
            if problem:
                out.append((line + 1, f"the byte buffer mark names `{n}`, {problem}"))
    return out


ALIAS_RE = re.compile(r"(?:&\s*)?(\w+)\s*(?:\[.*\]|[-+](?![-+=>]).*)?", re.S)


def conditional_values(expr):
    """The values EXPR can have: the branches of its conditionals, `a ? b : c ? d : e` -> [b, d, e]."""
    expr, depth, nested, mark = unwrap(expr.strip()), 0, 0, None
    for i, ch in enumerate(expr):
        depth += (ch in "([") - (ch in ")]")
        if depth == 0 and ch == "?":
            if mark is None:
                mark = i
            else:
                nested += 1
        elif depth == 0 and ch == ":" and mark is not None:
            if nested == 0:
                return conditional_values(expr[mark + 1:i]) + conditional_values(expr[i + 1:])
            nested -= 1
    return [expr]


UNREAD = "?"                                                              # a value or a write the text rule does not understand: never text


def value_at(text, i):
    """The assigned value that starts at TEXT[I]: up to the first `,` `;` `)` `]` `}` outside every bracket, or the `:` of a conditional around the assignment."""
    depth = marks = 0
    for j in range(i, len(text)):
        ch = text[j]
        if depth == 0 and (ch in ",;)]}" or ch == ":" and marks == 0):
            return text[i:j].strip() or UNREAD
        depth += (ch in "([{") - (ch in ")]}")
        if depth == 0:
            marks += (ch == "?") - (ch == ":")
    return UNREAD


# A function with one of these can set a pointer in a way no reader of assignments sees.
UNREADABLE = re.compile(r"\b_*(?:typeof(?:_unqual)?|asm|auto_type)_*\b")


def pointer_places(name, body):
    """[(how, value)]: every place of BODY (no comments, no string contents) that writes the pointer NAME, wherever it stands (a statement, a `for`
    head, a condition, an argument, after a comma), its parentheses gone: `((p)) = x` is `p = x`. The one reader of both rules: `pointer_writes` (text)
    and `MarkSource` (byte buffer marks). HOW is "=", "+=" or "-=" with the value; "*" for the statement `*p = x`, a stored
    character; "*?" for `*p = x` elsewhere, after a comma perhaps the declarator of `T *q, *p = x`; "&" for `&p`; "&[" for `&p[i]`; UNREAD for any other form (`p ^= x`, `M(p) = x`), its text as the value.
    `p++` and `--p` are no entry: they move inside the object."""
    out, body = [], body.replace("\\\n", "  ")
    for m in re.finditer(r"(?<![\w.])(?<!->)" + name + r"\b", body):
        a, b, called = m.start(), m.end(), False
        while True:                                             # `((p))` is `p`; the parentheses of `f(p)` are not redundant
            before, after = body[:a].rstrip(), body[b:]
            if not (before.endswith("(") and after.lstrip().startswith(")")):
                break
            a, b = len(before) - 1, b + after.index(")") + 1
            word = re.search(r"(\w+)\s*$", before[:-1])
            if word and word.group(1) not in KEYWORDS:
                a, called = word.start(1), True
                break
        before, after = body[:a].rstrip(), body[b:].lstrip()
        op = re.match(r"\+\+|--|(?:<<|>>|[-+*/%&|^])?=(?!=)", after)
        if called:
            if op:
                out.append((UNREAD, body[a:b] + " " + op.group(0)))
            continue
        if re.search(r"(?<!&)(?:&&)*&$", before):
            out.append(("&[" if after.startswith("[") else "&", ""))
        if not op or op.group(0) in ("++", "--"):
            continue
        value = value_at(body, len(body) - len(after) + op.end())
        if op.group(0) not in ("=", "+=", "-="):
            out.append((UNREAD, f"{name} {op.group(0)} {value}"))
            continue
        star = before[:-1].rstrip() if before.endswith("*") and op.group(0) == "=" else None
        word = re.search(r"(\w+)$", star) if star else None
        if star is None or word and word.group(1) not in KEYWORDS:              # `p = x`, `u8 *p = x`
            out.append((op.group(0), value))
        else:
            out.append(("*" if star[-1:] in ("", ";", "{", "}", ")") else "*?", value))
    return out


def pointer_writes(name, body):
    """Every value the pointer NAME is given in BODY, for the text rule: one entry per place that writes it (`pointer_places`). A move inside its object
    (`p++`, `--p`, `p += n`) gives none. Each form that is not `p = value` gives UNREAD (m7-bindings20afix2: the rule lists what it knows, not what it
    refuses)."""
    out = []
    for how, value in pointer_places(name, body):
        if how in ("+=", "-="):
            out += [] if re.fullmatch(r"\w+", value) else [UNREAD]
        elif how != "*":
            out.append(value if how in ("=", "*?") else UNREAD)
    return out


def element_writes(name, body):
    """True when BODY may store another pointer in an element of the `char **` NAME. Known harmless places: a read (`argv[i]`, `*argv[i]`), a stored
    character (`argv[i][0] = 0`, `*argv[i] = 0`) and the bare name as one whole argument of a call (`f(argc, argv)`). Each other place may be a
    store: `argv[i] = p`, `argv[i]++`, `&argv[i]`, `*argv`, `*(argv + i)`, an alias `v = argv`."""
    for m in re.finditer(r"(?<![\w.])(?<!->)" + name + r"\b", body):
        before, after = body[:m.start()].rstrip(" \t\n("), body[m.end():].lstrip()
        if not after.startswith("["):
            i, depth = m.start() - 1, 0
            while i >= 0 and body[i] not in ";{}" and (depth or body[i] != "("):        # back to the parenthesis the name stands in
                depth += (body[i] == ")") - (body[i] == "(")
                i -= 1
            word = re.search(r"(\w+)\s*$", body[:max(i, 0)]) if body[max(i, 0)] == "(" else None
            if not (word and word.group(1) not in KEYWORDS and body[:m.start()].rstrip()[-1:] in "(," and after[:1] in (",", ")")):
                return True
            continue
        depth = end = 0
        for end, ch in enumerate(after):
            depth += (ch == "[") - (ch == "]")
            if depth == 0:
                break
        rest = after[end + 1:].lstrip(" \t\n)")
        if rest.startswith("["):
            continue
        written = re.match(r"\+\+|--|(?:<<|>>|[-+*/%&|^])?=(?!=)", rest)
        if re.search(r"(?<!&)(?:&&)*&$|\+\+$|--$", before) or written and not (written.group(0) == "=" and before.endswith("*") and "(" not in body[len(before):m.start()]):
            return True
    return False


CAST_BYTES = r"\(\s*(?:const\s+)?" + BYTE_T + r"\s*(?:const\s*)?\*\s*\)\s*"


def text_tables(stripped):
    """The file's own arrays of text: `const char *const NAME[]`, whose elements nothing can write, set to strings, NULL and nothing else."""
    out, seen = set(), []
    code = blank_noncode(stripped)
    for m in re.finditer(r"^(?:static\s+)?(?:const\s+char|char\s+const)\s*\*\s*const\s+(\w+)\s*(?:\[[^\]]*\]\s*)=\s*(?=\{)", code, re.M):
        close = _bclose(code, m.end())
        if close > 0 and re.fullmatch(r'(?:[\s{},]|"[^"]*"|NULL\b|0\b|\[\s*\w+\s*\]\s*=)*', code[m.end():close + 1]):
            out.add(m.group(1))
        seen.append(m.group(1))
    return {n for n in out if seen.count(n) == 1}


def text_pointers(head, body, args, charptrs, string_cursor, byteptrs=(), tables=(), text_member=lambda value: False):
    """The char pointers of a function that hold text, so that `out[0]` and `base + 1` are characters (m7-bindings20afix1):
    a `const char *` parameter, a `char *` parameter followed by its `size_t` size, and a local that is a cursor into one of them, into an
    argument (`argv[i]` of a `char **`) or into an environment string. Every place that writes such a pointer (`pointer_writes`) must be understood
    and give it text: one cast, one other pointer, one unknown call or form, and it is a byte pointer as before. So is a name declared twice with
    another type, and every name of a function with `typeof` or `asm` in it.
    Three more sources are proven text (m7-hooklint20afix2): an element of `tables` (`text_tables`), a member `text_member` says is declared
    `const char *`, and another text pointer through a cast to a byte pointer, which is how a `const u8 *` (one of `byteptrs`) becomes a cursor into
    text. What a caller passes in a parameter that is no text parameter is unknown, whatever is assigned later."""
    if UNREADABLE.search(body):
        return set()
    vectors = set(re.findall(r"\bchar\s*\*\s*(?:const\s*)?\*\s*(\w+)", head)) | set(re.findall(r"\bchar\s*\*\s*(\w+)\s*\[\s*\]", head))
    vectors = {v for v in vectors if not pointer_writes(v, body) and not element_writes(v, body)}
    params, values = set(), {}
    for i, arg in enumerate(args):
        m = re.fullmatch(r"\s*(const\s+)?char\s*(const\s*)?\*\s*(?:const\s+)?(\w+)\s*", arg)
        if m and (m.group(1) or m.group(2) or i + 1 < len(args) and re.fullmatch(r"\s*(?:const\s+)?size_t\s+\w+\s*", args[i + 1])):
            params.add(m.group(3))
    unknown = {w for arg in args for w in re.findall(r"(\w+)\s*(?:\[[^\]]*\]\s*)*$", arg)} - params
    for n in {*charptrs, *byteptrs}:
        types = [(ty, stars) for ty, stars in re.findall(r"\b(\w+)\s*(\*[\s*]*)(?:const\s+)?" + n + r"\b", head + ";" + body) if ty not in KEYWORDS]
        if any(stars.count("*") > 1 for _, stars in types) or {ty for ty, _ in types} - {"char"} and (n in charptrs or len({ty for ty, _ in types}) > 1):
            continue
        given = [UNREAD] * (n in unknown) + [v for w in pointer_writes(n, body) for v in conditional_values(w)]
        if n in params or given:
            values[n] = given
    texts = set(values)

    def is_text(value):
        value = unwrap(re.sub(r"^(?:" + CAST_BYTES + r")+(?=[\w(\"])", "", value))
        if value in ("NULL", "0") or re.fullmatch(r'(?:"[^"]*"\s*)+', value):
            return True
        call = re.match(r"(?:SDL_)?getenv\s*\(", value)
        if call:
            return close_paren(value, call.end() - 1) == len(value) - 1
        if string_cursor(value):
            base = re.match(r"(?:" + STRING_SEARCH + r"\s*\(|[(\s])*(\w+)", value).group(1)
            return base in texts or base not in charptrs        # not a char pointer: a char array
        m = re.fullmatch(r"(\w+)\s*(?:[-+]\s*\w+)?", value)
        item = re.fullmatch(r"(\w+)\s*\[[^\[\]]*\]", value)
        return bool(m and m.group(1) in texts or item and (item.group(1) in vectors or item.group(1) in tables)
                    or text_member(re.sub(r"\s*[-+]\s*\w+$", "", value)))

    while True:
        bad = {n for n in texts if not all(is_text(v) for v in values[n])}
        if not bad:
            return texts
        texts -= bad


def byte_pointer_info(func_text, file_arrays=(), buffers=(), marked=(), tables=(), text_member=lambda value: False,
                      one_copy=lambda name, roots: False):
    """(pointers, arrays) of a function: the names declared `u8 *` / `s8 *` (parameters and locals, every comma declarator) that are not an alias of a table
    or a string, and the names declared as arrays (any type) plus the pointers that are such an alias. An alias is a pointer set (by its declaration or a later
    assignment) to a string, a global table `D_x` or a local array, bare or indexed (`D_x`, `D_x + i * 4`, `&D_x[i]`, `buf + 4`, `&buf[i]`), through a cast or parentheses:
    its storage is a byte table, whatever the pointer's own type (a `D_x` that is not a `u8 *` / `s8 *` alias must be a table declared in the file: a `PL_WORK *pl = (PL_WORK *)Player_work`
    is a record view). Char pointers returned by strchr/strrchr/strstr/strpbrk over a string (a char pointer or array, plus or minus an offset, or
    another such search) are string cursors; their aliases remain strings (m7-toolcarry5). `text_pointers` are text.
    Plain bytes by declaration (m7-hooklint20a): `buffers` (the byte arrays the file itself defines) and the names in `marked`. That holds for the name itself:
    the alias scan never sees it. A copy needs a mark of its own, or `one_copy(name, roots)` proves it (`MarkSource.one_copy_of`; m7-hooklint20afix3).
    `tables`: the file's `text_tables`; `text_member`: whether the text of a value is a member declared `const char *`."""
    text = blank_noncode(func_text)
    brace = text.find("{")
    head = text[:brace] if brace >= 0 else text
    body = text[brace + 1:] if brace >= 0 else ""
    ptrs, arrays, inits, anyptr, charptrs = {}, set(), {}, set(), set()
    quals = r"(?:(?:" + "|".join(QUALS) + r")\s+)*"

    def add(chunk):
        chunk = re.sub(r"^\s*for\s*\(\s*", "", chunk)
        m = re.match(r"\s*" + quals + r"([A-Za-z_]\w*)(?:\s+|(?=\*))(.+)$", chunk, re.S)
        if not m or m.group(1) in KEYWORDS:
            return
        is_byte = m.group(1) in re.findall(r"[a-z0-9]+", BYTE_T)
        for d in split_top(m.group(2)):
            d = d.strip()
            nm = re.match(r"(\*+)\s*(?:(?:const|volatile)\s+)*\(?\s*(\w+)\s*\)?\s*(\[)?", d)
            if re.match(r"\w+\s*\[", d):
                arrays.add(re.match(r"\w+", d).group(0))
            elif is_byte and re.match(r"(?:\(\s*)+\w+\s*\)[\s)]*\[", d):      # `u8 (raw)[16]`
                arrays.add(re.search(r"\w+", d).group(0))
            elif nm and nm.group(3):
                arrays.add(nm.group(2))
            elif nm:
                anyptr.add(nm.group(2))
                if m.group(1) == "char":
                    charptrs.add(nm.group(2))
                if "=" in d:
                    inits[nm.group(2)] = d.split("=", 1)[1].strip()
                if is_byte and nm.group(1) == "*":              # `char **argv` holds pointers: `argv[1]` is no byte offset
                    ptrs[nm.group(2)] = True

    pm = re.search(r"\((.*)\)\s*$", head, re.S)
    # Hosted main's second parameter indexes argument strings. Skip only
    # that declarator so a shadowing local or an explicit byte cast is
    # still checked. Do not grant the name a function-wide array exemption.
    args = split_top(pm.group(1)) if pm else []
    hosted = re.fullmatch(
        r"\s*int\s+main\s*\(\s*int\s+[A-Za-z_]\w*\s*,\s*"
        r"char\s*\*\s*(?:\*\s*argv|argv\s*\[\s*\])\s*\)\s*", head)
    for index, prm in enumerate(args):
        if not (hosted and index == 1):
            add(prm)
    for chunk in re.split(r"[;{}]", body):
        add(chunk)
    for m in re.finditer(r"(?<![\w.>])(\w+)\s*=\s*([^;={}][^;{}]*);", body):    # a value never runs past a brace
        inits[m.group(1)] = (inits[m.group(1)] + " | " if m.group(1) in inits else "") + m.group(2).strip()
    # An assignment as the first operand of a parenthesized comma expression (`if (x && (p = D_x, D_y[0] != 0xFF))`, st00 Stg_watch_update):
    # the statement regex above stops at the block's `{`, so it never reads one.
    for m in re.finditer(r"\(\s*(\w+)\s*=\s*([^;=,()][^;=,()]*),", body):
        inits[m.group(1)] = (inits[m.group(1)] + " | " if m.group(1) in inits else "") + m.group(2).strip()

    # A char pointer set from a cast (`char *rec = (char *)r;`) is a byte view of a record, not a string, and so is a copy of
    # one: the strchr cursor exemption below never takes it as its source (toolcarry1 review #2, m7-toolcarry2). Enclosing
    # parentheses hide neither (`((char *)r)`, a copy `(v)`; toolcarry2 review #2, m7-decompprep1).
    def cast_view(n, seen=()):
        for r in (unwrap(x) for x in inits.get(n, "").split(" | ")):
            if re.match(r"\(\s*(?:const\s+|volatile\s+|unsigned\s+|signed\s+)*char\s*\*", r):
                return True
            if r in charptrs and r not in seen and r != n and cast_view(r, seen + (n,)):
                return True
        return False

    def plain_offset(suffix):
        """SUFFIX (the text after a string base) is empty or a plain `+ n` / `- n` offset: outside parentheses and brackets it
        holds only names, numbers, member access and arithmetic, so no conditional, comma, assignment, comparison or logical
        operator can swap the whole argument for another pointer (`s + n ? rec : s`; toolcarry5 review #1, m7-toolcarry5fix1).
        When in doubt it is not one, and the search is no string cursor."""
        if not suffix.strip():
            return True
        flat, prev = suffix, None
        while flat != prev:                                     # collapse groups, innermost first
            prev, flat = flat, re.sub(r"\([^()\[\]]*\)|\[[^()\[\]]*\]", "0", flat)
        flat = flat.replace("->", ".")
        return (re.fullmatch(r"\s*[-+](?![-+=])[\w\s.+\-*/%]*", flat, re.S) is not None
                and not re.search(r"[-+*/%]\s*$|\+\+|--", flat))

    def string_cursor(expr, depth=0):
        """EXPR is a string search over a string: `strchr(s, c)`, `strstr(s + n, "..")`, `strpbrk(strchr(s, c), "..")` (also
        strrchr), its first argument a char pointer or array (not a cast record view), that pointer plus or minus an offset, or
        another such search (m7-toolcarry5: carried row 201 #1, the shapes beyond the first exemption)."""
        call = re.match(STRING_SEARCH + r"\s*\(", expr)
        if not call or depth > 4 or close_paren(expr, call.end() - 1) != len(expr) - 1:
            return False
        first = unwrap(split_top(expr[call.end():-1])[0].strip())
        base = re.fullmatch(r"([A-Za-z_]\w*)(.*)", first, re.S)
        if base and plain_offset(base.group(2)):
            return base.group(1) in (charptrs | arrays) and not cast_view(base.group(1))
        inner = re.match(STRING_SEARCH + r"\s*\(", first)              # another search, bare or plus an offset
        end = close_paren(first, inner.end() - 1) if inner else -1
        if end < 0 or not plain_offset(first[end + 1:]):
            return False
        return string_cursor(first[:end + 1], depth + 1)

    def is_alias(n):
        for r in (x.strip() for x in inits.get(n, "").split(" | ")):
            core = unwrap(re.sub(CAST_PTR + "+", "", r.strip()))         # `(u8 *)(D_x + 4)`: the cast goes, then the parentheses
            core = unwrap(re.sub(CAST_PTR + "+", "", core))
            if core.startswith('"'):
                return True
            # strchr/strrchr/strstr/strpbrk return cursors into a string. Keep this exemption
            # on char pointers; an arbitrary byte view of a record is not one.
            if n in charptrs and string_cursor(core):
                return True
            am = ALIAS_RE.fullmatch(core)
            if am and ((re.fullmatch(r"D_\w+", am.group(1)) and (n in ptrs or am.group(1) in file_arrays)) or am.group(1) in arrays):
                return True
        return False

    while True:                                                 # `u8 *q = p;` of an alias `p` is one too
        more = {n for n in anyptr if n not in arrays and is_alias(n)}
        if not more:
            break
        arrays |= more
    texts = text_pointers(head, body, args, charptrs, string_cursor, set(ptrs) - charptrs, set(tables) - anyptr - arrays, text_member)
    own = {n for n in marked if n in ptrs} | {b for b in buffers if b not in anyptr}       # a pointer that hides the file's array is judged itself
    own |= {n for n in ptrs if n in inits and n not in arrays | texts | own and one_copy(n, own)}
    return {n: True for n in ptrs if n not in arrays | texts | own}, arrays | own


def added_indices(orig, new):
    """Indices (0-based) of the lines of `new` that a line diff against `orig` adds or changes. A line whose text also occurs somewhere else in `orig` still counts when it
    is new at its place (run 10: `*(u32 *)((u8 *)arg0 + 0x1C) = 0;` was in the neighbouring function, so the text-set test of `added` never saw the copy)."""
    nl = [x.strip() for x in new.splitlines()]
    if not orig:
        return set(range(len(nl)))
    ol = [x.strip() for x in orig.splitlines()]
    out = set()
    for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, ol, nl, autojunk=False).get_opcodes():
        if tag in ("insert", "replace"):
            out.update(range(j1, j2))
    return out


def layout_covered(nl, i):
    """Line i has a tagged comment line right above it, or a descriptive `/* PS1-layout: ... */` comment line opens the run of statements it is in (no blank line, no
    closing brace between). (The tag on the line itself is judged per view by `view_hits`.)"""
    if i and "PS1-layout" in nl[i - 1] and nl[i - 1].lstrip().startswith(("/*", "//")):
        return True
    j = i - 1
    while j >= 0 and nl[j].strip() and not nl[j].lstrip().startswith("}"):
        if nl[j].lstrip().startswith(("/*", "//")) and "PS1-layout:" in nl[j]:
            return True
        if nl[j].rstrip().endswith("{"):
            break
        j -= 1
    return False


def loaded_by_star(c, i):
    """True when the text `c` before index `i` ends in a unary `*` (`*p + 8`, `*(u8 *)p + 8`, `(u8)(*cnt + 1)`): the name at `i` is the operand of a dereference, so
    the `+` adds to the LOADED value; `*(p + 8)` has the `+` inside the parentheses and is not this."""
    s = c[:i].rstrip()
    while s.endswith("*"):
        s = s[:-1].rstrip()
        if not _unary_before(s):
            return False
        if not s.endswith("*"):
            return True
    return False


FLOAT_PTR = r"(?:^|(?<=[;{}]))\s*(?:(?:" + "|".join(QUALS) + r")\s+)*(?:float|double)\b(?:[^;(){}]*?,)?\s*\**"      # a declaration that starts a statement, up to one of its names


def float_pointer(text, name, use):
    """True when the declaration of NAME in force at index USE of the function TEXT (no comments or strings) is a `float *` / `double *`: the
    last one before USE whose block is still open there. The rules read a function's names flat, so a `u8 *p` of one block would stand for
    the `float *p` of the next (fsr1.c, m7-opttable1fix1). A byte pointer's declaration counts wherever it stands (a `for (u8 *p = ...`,
    a parameter), a float's only at the start of a statement: when in doubt the name stays a byte pointer."""
    if not re.search(r"\b(?:float|double)\b", text):
        return False
    declared = {}
    for is_float, rx in ((True, FLOAT_PTR), (False, r"\b" + BYTE_T + r"\b[^;(){}]*?")):
        for m in re.finditer(rx + r"\*\s*(?:(?:const|volatile)\s+)*(" + re.escape(name) + r")\b(?!\s*[\[(])", text[:use]):
            declared[m.start(1)] = is_float
    for at in sorted(declared, reverse=True):
        depth = 0
        for ch in text[at:use]:
            depth += (ch == "{") - (ch == "}")
            if depth < 0:
                break
        if depth >= 0:
            return declared[at]
    return False


def view_hits(new, added_idx):
    """(line number, text, what) of every added line that makes a byte-offset view of a record without the layout tag: `(u8 *)NAME + CONST`, `((u8 *)NAME)[CONST]`,
    and `P[CONST]` / `P + CONST` where P is a local or parameter declared `u8 *` / `s8 *` that is not a table or string alias. Arrays (a file-level table, a buffer local)
    are fine, and so is text or a buffer by its declaration or its mark (`byte_pointer_info`); so are non-byte pointers (`packet[4]` of a `u32 *packet`), also where another block of the function has a byte pointer of the same name
    and this one is a `float *` (`float_pointer`). The tag covers a line with ONE view wherever it stands on the line; on a line with several views
    (a call's arguments) each view needs its own tag right after it; or the line is covered by the comment line(s) above (`layout_covered`)."""
    nl = new.splitlines()
    stripped = strip_comments(new)
    code = stripped.splitlines()
    file_arrays = set(re.findall(r"^(?:extern\s+)?(?:const\s+)?\w+(?:\s+\w+)?\s+\**\s*(\w+)\s*\[", stripped, re.M))
    buffers = file_byte_arrays(stripped)
    marked = marked_buffers(new)
    tables, types = text_tables(stripped), []
    spans = []              # (first line, last line, text, byte pointers, arrays) of every function
    for m in BODY.finditer(stripped):
        def text_member(value, code=m.group(0)):
            if not re.search(r"(?:->|\.)\s*[A-Za-z_]\w*$", value):
                return False
            types[:] = types or [SourceTypes(new)]              # only a file with such a value pays for the headers
            return MarkSource(code, "", buffers, types[0]).text_member(value)

        def one_copy(name, roots, code=m.group(0)):
            if not any(re.search(rf"\b{re.escape(name)}\s*=[^;]*\b{re.escape(r)}\b", code) for r in roots):
                return False
            types[:] = types or [SourceTypes(new)]
            return MarkSource(code, name, buffers, types[0]).one_copy_of(roots)
        ptrs, arrays = byte_pointer_info(m.group(0), file_arrays, buffers, marked.get(m.end(), ()), tables, text_member, one_copy)
        spans.append((new.count("\n", 0, m.start()), new.count("\n", 0, m.end()), ptrs, arrays, m.start(), blank_noncode(m.group(0))))
    starts = [0]            # the index in `stripped` at which each line begins
    for l in stripped.splitlines(keepends=True):
        starts.append(starts[-1] + len(l))
    out = []
    for i, l in enumerate(nl):
        if i not in added_idx or layout_covered(nl, i):
            continue
        c = code[i]
        ptrs, arrays, at, body = {}, buffers, 0, ""
        for a, b, p, ar, start, text in spans:
            if a <= i <= b:
                ptrs, arrays, at, body = p, ar, start, text
                break
        found = []          # (start, end, what)
        for what, rx in VIEW_RE:
            for m in rx.finditer(c):
                root = re.split(r"->|\.", re.sub(r"\s+", "", m.group(1)))[0]
                if (int(m.group(2), 0) == 0 and what.endswith("+ CONST")) or root in file_arrays or root in arrays:
                    continue
                if what.endswith("+ CONST") and m.group(0).count("(") == m.group(0).count(")") and loaded_by_star(c, m.start()):
                    continue                                    # `*(u8 *)p + 8`: a loaded byte plus 8 (`*(u8 *)(p + 8)` has its `+` inside the parentheses)
                found.append((m.start(), m.end(), what))
        for n in ptrs:
            for m in re.finditer(r"(?<![\w.>])" + re.escape(n) + r"\s*(?:\[\s*(" + CONST_N + r")\s*\]|\+\s*(" + CONST_N + r")\b)", c):
                if m.group(2) is not None and (not int(m.group(2), 0) or loaded_by_star(c, m.start())):
                    continue                                    # `+ 0`, or `*p + 8`: a loaded byte plus 8
                if any(f[0] <= m.start() and m.end() <= f[1] for f in found) or float_pointer(body, n, starts[i] + m.start() - at):
                    continue
                found.append((m.start(), m.end(), f"{n}[CONST]" if m.group(1) is not None else f"{n} + CONST"))
        if not found:
            continue
        tags = [t.start() for t in re.finditer(r"/\*(?:(?!\*/).)*PS1-layout|//.*PS1-layout", l)]
        found.sort()
        groups = [[found[0]]]           # views in one argument / statement; a comma outside the views' own parentheses starts the next group
        for f in found[1:]:
            depth, sep = 0, False
            for ch in c[groups[-1][-1][1]:f[0]]:
                depth += (ch == "(") - (ch == ")")
                if ch == "," and depth <= 0:
                    sep = True
            if sep:
                groups.append([f])
            else:
                groups[-1].append(f)
        for gi, g in enumerate(groups):
            en = g[-1][1]
            last = gi == len(groups) - 1
            if not any(t >= en and (last or re.match(r"[\s)\]]*$", l[en:t])) for t in tags):
                out.append((i + 1, l.strip(), g[0][2]))
                break
    return out


# ---- run 8 r5 (m7-swarm8-fix r5): check 3c, a pointer taken from a field's address and used past that field ----
# A small expression walker, not a C parser: it reads the statements of a function in order, keeps for every pointer local the provenance of its last
# straight-line value (`(field, field size, byte offset, element size)`), and checks the places that USE a pointer: `*P`, `P[i]`, `P->m` at or past the end
# of the field, and a pointer formed more than one past the end. A conditional assignment, `p++`, `p += k` or `&p` ends the provenance (no guess).
ASSIGN_OPS = {"=", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<=", ">>="}
PREC = {"||": 1, "&&": 2, "|": 3, "^": 4, "&": 5, "==": 6, "!=": 6, "<": 7, ">": 7, "<=": 7, ">=": 7, "<<": 8, ">>": 8, "+": 9, "-": 9, "*": 10, "/": 10, "%": 10}
BYTE1 = {"u8", "s8", "char", "void", "uint8", "sint8"}
TOKEN = re.compile(r"\s*(?:(0[xX][0-9A-Fa-f]+[uUlL]*|\d+[uUlL]*)|([A-Za-z_]\w*)|(\"(?:\\.|[^\"\\])*\"|'(?:\\.|[^'\\])*')|(->|<<=|>>=|\+\+|--|<<|>>|<=|>=|==|!=|&&|\|\||[-+*/%&|^]=|\S))")


class PErr(Exception):
    pass


class N:
    __slots__ = ("k", "kids", "v", "s", "e")

    def __init__(self, k, kids=(), v=None, s=0, e=0):
        self.k, self.kids, self.v, self.s, self.e = k, kids, v, s, e


class Parser:
    """Precedence-climbing reader of one C expression (no declarations, no statements): casts to a known type, sizeof, calls, members, index, ?: and assignment."""

    def __init__(self, src):
        self.t = [("num" if m.group(1) else "id" if m.group(2) else "str" if m.group(3) else "op", m.group(0).strip(), m.start(m.lastindex), m.end()) for m in TOKEN.finditer(src)]
        self.i = 0

    def peek(self, k=0):
        return self.t[self.i + k] if self.i + k < len(self.t) else None

    def op(self, text, k=0):
        t = self.peek(k)
        return bool(t and t[0] == "op" and t[1] == text)

    def take(self):
        if self.i >= len(self.t):
            raise PErr
        self.i += 1
        return self.t[self.i - 1]

    def end(self):
        return self.t[self.i - 1][3]

    def expect(self, text):
        if not self.op(text):
            raise PErr
        return self.take()

    def parse(self):
        e = self.comma()
        if self.i != len(self.t):
            raise PErr
        return e

    def comma(self):
        e = self.assign()
        while self.op(","):
            self.take()
            r = self.assign()
            e = N("comma", (e, r), None, e.s, self.end())
        return e

    def assign(self):
        left = self.cond()
        t = self.peek()
        if t and t[0] == "op" and t[1] in ASSIGN_OPS:
            self.take()
            r = self.assign()
            return N("assign", (left, r), t[1], left.s, self.end())
        return left

    def cond(self):
        c = self.binary(1)
        if self.op("?"):
            self.take()
            a = self.comma()
            self.expect(":")
            b = self.cond()
            return N("cond", (c, a, b), None, c.s, self.end())
        return c

    def binary(self, minp):
        left = self.unary()
        while True:
            t = self.peek()
            p = PREC.get(t[1]) if t and t[0] == "op" else None
            if p is None or p < minp:
                return left
            self.take()
            r = self.binary(p + 1)
            left = N("bin", (left, r), t[1], left.s, self.end())

    def type_at(self):
        """(base, stars, index after the `)`) when a parenthesised type starts at the `(` under the cursor (`(u8 *)`, `(StgSub *)`, `(u32)`), else None."""
        j, words, stars = self.i + 1, [], 0
        while j < len(self.t):
            t = self.t[j]
            if t[0] == "id" and t[1] in ("const", "volatile", "struct", "union", "enum"):
                j += 1
            elif t[0] == "id" and not stars:
                words.append(t[1])
                j += 1
            elif t[0] == "op" and t[1] == "*" and words:
                stars += 1
                j += 1
            else:
                break
        if not (j < len(self.t) and self.t[j][0] == "op" and self.t[j][1] == ")") or not words:
            return None
        if not stars and not (len(words) == 1 and _typeish(words[0])):
            return None
        return words[-1], stars, j + 1

    def unary(self):
        t = self.peek()
        if t is None:
            raise PErr
        if t[0] == "op" and t[1] in ("*", "&", "!", "~", "-", "+", "++", "--"):
            self.take()
            e = self.unary()
            return N("un", (e,), t[1], t[2], self.end())
        if t[0] == "op" and t[1] == "(":
            ty = self.type_at()
            if ty:
                self.i = ty[2]
                e = self.unary()
                return N("cast", (e,), (ty[0], ty[1]), t[2], self.end())
        if t[0] == "id" and t[1] == "sizeof":
            self.take()
            ty = self.type_at() if self.op("(") else None
            if ty:
                self.i = ty[2]
                return N("sizeof", (), None, t[2], self.end())
            e = self.unary()
            return N("sizeof", (e,), None, t[2], self.end())
        return self.postfix()

    def postfix(self):
        e = self.primary()
        while True:
            t = self.peek()
            if not (t and t[0] == "op"):
                return e
            if t[1] == "[":
                self.take()
                i = self.comma()
                self.expect("]")
                e = N("idx", (e, i), None, e.s, self.end())
            elif t[1] == "(":
                self.take()
                args = []
                while not self.op(")"):
                    args.append(self.assign())
                    if self.op(","):
                        self.take()
                    elif not self.op(")"):
                        raise PErr
                self.take()
                e = N("call", (e,) + tuple(args), None, e.s, self.end())
            elif t[1] in ("->", "."):
                self.take()
                n = self.take()
                if n[0] != "id":
                    raise PErr
                e = N("mem", (e,), (t[1], n[1]), e.s, n[3])
            elif t[1] in ("++", "--"):
                self.take()
                e = N("post", (e,), t[1], e.s, t[3])
            else:
                return e

    def primary(self):
        t = self.take()
        if t[0] in ("num", "id", "str"):
            return N(t[0], (), t[1], t[2], t[3])
        if t[0] == "op" and t[1] == "(":
            e = self.comma()
            self.expect(")")
            e.s, e.e = t[2], self.end()                          # the parentheses belong to the text of the expression
            return e
        raise PErr


def split_stmts(body):
    """[(text, boundary)] of a normalised body: chunks ended by a `;`, `{` or `}` outside every parenthesis."""
    out, depth, start = [], 0, 0
    for i, ch in enumerate(body):
        if ch == "(":
            depth += 1
        elif ch == ")":
            depth = max(depth - 1, 0)
        elif depth == 0 and ch in ";{}":
            out.append((body[start:i], ch))
            start = i + 1
    out.append((body[start:], ""))
    return out


class FieldWalker:
    """Check 3c over one normalised function text; `run()` returns the hits as (text, field, offset, field size)."""

    def __init__(self, text, raw, sizes, by, fields, defines):
        self.text, self.raw, self.sizes, self.by, self.fields, self.defines = text, raw, sizes, by, fields, defines
        self.scopes, self.cond_stack, self.declared, self.hits, self.src = [{}], [False], {}, [], ""

    # -- helpers --
    def lookup(self, name):
        for sc in reversed(self.scopes):
            if name in sc:
                return sc[name]
        return None

    def setvar(self, name, prov):
        for sc in reversed(self.scopes):
            if name in sc:
                sc[name] = prov
                return
        self.scopes[-1][name] = prov

    def elem_size(self, ty):
        return 1 if ty in BYTE1 else self.sizes.get(ty)

    def field_size(self, var, name):
        """Size of the field `name` of the record the variable `var` points to: the record's own declared type; a type the lint cannot read gives None (no guess)."""
        t = self.declared.get(var)
        if t is None:
            return self.fields.get(name)                      # the variable's type is not declared in the function: the smallest field of that name
        return self.by.get(t[0], {}).get(name)

    def cval(self, node):
        t = self.src[node.s:node.e]
        t = re.sub(r"\bsizeof\s*\(\s*(\w+)\s*\)", lambda m: str(self.sizes.get(m.group(1), "?")), t)
        for _ in range(3):
            t = re.sub(r"\b[A-Za-z_]\w*\b", lambda m: self.defines.get(m.group(0), m.group(0)), t)
        return const_value(t, self.raw)

    # -- provenance of a pointer expression: (field, field size, offset or None, element size or None) --
    def pv(self, n):
        if n.k == "id":
            return self.lookup(n.v)
        if n.k == "un" and n.v == "&" and n.kids[0].k == "mem":
            m = n.kids[0]
            base = m.kids[0]
            if base.k != "id":
                return None
            sz = self.field_size(base.v, m.v[1])
            return (m.v[1], sz, 0, sz) if sz else None
        if n.k == "cast":
            p = self.pv(n.kids[0])
            ty, stars = n.v
            if not p or stars != 1:
                return None
            return (p[0], p[1], p[2], self.elem_size(ty))
        if n.k == "post":
            return self.pv(n.kids[0])
        if n.k == "bin" and n.v in ("+", "-"):
            p, other = self.pv(n.kids[0]), n.kids[1]
            if not p and n.v == "+":
                p, other = self.pv(n.kids[1]), n.kids[0]
            if not p:
                return None
            k = self.cval(other)
            if k is None or p[2] is None or p[3] is None:
                return (p[0], p[1], None, p[3])
            return (p[0], p[1], p[2] + (k if n.v == "+" else -k) * p[3], p[3])
        return None

    def flag(self, n, p, off):
        self.hits.append((self.src[n.s:n.e], p[0], off, p[1]))

    # -- the walk --
    def visit(self, n, chain, cond):
        """Check the uses in `n`; `chain`: n is the pointer operand of an enclosing access or pointer arithmetic (that one is checked, not this)."""
        k = n.k
        if k == "sizeof":
            return
        if k == "assign":
            left, right = n.kids
            self.visit(right, False, cond)
            if left.k == "id":
                p = None
                if n.v == "=" and not cond and not any(self.cond_stack):
                    p = self.pv(right)
                    d = self.declared.get(left.v)
                    if p and d:
                        p = (p[0], p[1], p[2], self.elem_size(d[0]) if d[1] == 1 else None)
                    if p and ((d and d[1] != 1) or (p[2] is not None and p[2] > p[1])):
                        p = None
                self.setvar(left.v, p)
            else:
                self.visit(left, False, cond)
            return
        if k in ("un", "post") and n.v in ("++", "--", "&") and n.kids[0].k == "id":
            self.setvar(n.kids[0].v, None)
            return
        if k == "un" and n.v == "*":
            p = self.pv(n.kids[0])
            if p and p[2] is not None and p[2] >= p[1]:
                self.flag(n, p, p[2])
            self.visit(n.kids[0], True, cond)
            return
        if k == "idx":
            p = self.pv(n.kids[0])
            if p and p[2] is not None and p[3] is not None:
                i = self.cval(n.kids[1])
                if i is not None and p[2] + i * p[3] >= p[1]:
                    self.flag(n, p, p[2] + i * p[3])
            self.visit(n.kids[0], True, cond)
            self.visit(n.kids[1], False, cond)
            return
        if k == "mem" and n.v[0] == "->":
            p = self.pv(n.kids[0])
            if p and p[2] is not None and p[2] >= p[1]:
                self.flag(n, p, p[2])
            self.visit(n.kids[0], True, cond)
            return
        if k == "bin" and n.v in ("+", "-"):
            p = self.pv(n)
            if p and not chain and p[2] is not None and p[2] > p[1]:      # one past the end is a legal pointer; beyond is not
                self.flag(n, p, p[2])
            self.visit(n.kids[0], bool(p), cond)
            self.visit(n.kids[1], False, cond)
            return
        if k == "cast":
            self.visit(n.kids[0], chain, cond)
            return
        for c in n.kids:
            self.visit(c, False, cond)

    def expr(self, text, cond):
        text = text.strip()
        if not text:
            return
        self.src = text
        try:
            n = Parser(text).parse()
        except PErr:
            return
        self.visit(n, False, cond)

    def decl(self, rd, cond):
        ty, ds = rd
        for name, stars, arr, init in ds:
            p = None
            if init:
                self.src = init
                try:
                    n = Parser(init).parse()
                except PErr:
                    n = None
                if n is not None:
                    self.visit(n, False, cond)
                    if stars == 1 and not arr and not cond and not any(self.cond_stack):
                        p = self.pv(n)
                        if p:
                            p = (p[0], p[1], p[2], self.elem_size(ty))
                            if p[2] is not None and p[2] > p[1]:
                                p = None
            self.declared[name] = (ty, 0 if arr else stars)
            self.scopes[-1][name] = p

    def stmt(self, c, cond):
        rd = read_decl(c)
        if rd:
            self.decl(rd, cond)
        elif c.startswith("return") and not _w(c[6:7] or " "):
            self.expr(c[6:], cond)
        elif not re.match(r"(?:goto|break|continue)\b", c):
            self.expr(c, cond)

    def chunk(self, c, cond):
        c = c.strip()
        while c:
            m = re.match(r"(?:case\b[^:?]*:|default\s*:)\s*|(?:else|do)\b\s*", c)
            if m:
                c, cond = c[m.end():], True
                continue
            m = re.match(r"(?:if|while|for|switch)\s*\(", c)
            if not m:
                break
            k = match_close(c, m.end() - 1)
            if k < 0:
                return
            for part in split_top(c[m.end():k], ";"):
                self.expr(part, True)
            c, cond = c[k + 1:].strip(), True
        if c:
            self.stmt(c, cond)

    def run(self):
        text = self.text
        brace = text.find("{")
        if brace < 0:
            return self.hits
        for ty, ds in decl_stmts(text[:brace + 1]):
            for name, stars, arr, _ in ds:
                self.declared[name] = (ty, 0 if arr else stars)
        for c, b in split_stmts(text[brace + 1:]):
            ctrl = bool(re.match(r"\s*(?:else\b|do\b|(?:if|while|for|switch)\s*\(|case\b|default\s*:)", c))
            self.chunk(c, False)
            if b == "{":
                self.scopes.append({})
                self.cond_stack.append(ctrl)
            elif b == "}" and len(self.scopes) > 1:
                self.scopes.pop()
                self.cond_stack.pop()
        return self.hits


def _blank(m):
    t = m.group(0)
    if t[0] == "/":
        return re.sub(r"[^\n]", " ", t)
    return t[0] + re.sub(r"[^\n]", " ", t[1:-1]) + t[-1]


def blank_noncode(text):
    """`text` with every comment and the inside of every string / character literal replaced by spaces (newlines and indices kept)."""
    return re.sub(r"/\*.*?\*/|//[^\n]*|\"(?:\\.|[^\"\\\n])*\"|'(?:\\.|[^'\\\n])*'", _blank, text, flags=re.S)


def player_decls(text):
    """The declaration statements of `text` (comments and strings blanked, whitespace collapsed) that declare `Player_work`: `extern u8 Player_work[];`, `u8 x, Player_work[4];`,
    `u8 Player_work[0x400] = {0};`, also over several lines. Every comma declarator is read."""
    out = []
    for stmt in re.split(r"[;{}]", re.sub(r"^[ \t]*#.*$", "", blank_noncode(text), flags=re.M)):          # preprocessor lines end no statement: drop them
        st = re.sub(r"\s+", " ", stmt).strip()
        if "Player_work" not in st:
            continue
        pieces = split_top(st)
        m = re.match(r"(extern )?([A-Za-z_]\w*)[\w *]*?[ *](\w+) ?(?:\[[^\]]*\] ?)*(?:=.*)?$", pieces[0])
        if not m or (not m.group(1) and m.group(2) in KEYWORDS):
            continue
        names = [m.group(3)]
        for piece in pieces[1:]:
            m2 = re.match(r"\s*\**\s*(\w+)\s*(?:\[[^\]]*\]\s*)*(?:=.*)?$", piece)
            names.append(m2.group(1) if m2 else "")
        if "Player_work" in names:
            out.append(st + ";")
    return out


# ---- run 15 (m7-headers6): check 3d, the extent of what a pointer expression covers ----
# The reviewers of waves 13 and 14 found the same class by hand: a pointer, view or address whose OBJECT is smaller than what is accessed through it
# (a `StgTail348 *` of 0x3C bytes used at +0x44, `&arg0->f1C` handed to a callee that reads three words, `(StgSpawnCur *)rec->f4E0` over a 0x14-byte array).
# Check 3d computes, for a pointer expression, the bytes from its address to the end of the object it was taken from (`ext`; None: not known), and flags
#  (a) a dereference, index or `->` member through it that leaves that extent, (b) a cast to a COMPLETE record type larger than the extent,
#  (c) a call argument whose extent is below what the callee touches (CALLEE_NEED).
# Where the extent is known: `&lvalue` (the lvalue's size: a scalar member, a local aggregate, a nested member of a record), an array member or local array
# (it decays), a local or parameter declared `T *` with T a COMPLETE record type, and `ptr +/- constant` of those. Unknown: anything through a call, a
# global, a partial record (an assert tag with "partial": StgRec) or a non-constant offset: no verdict.
# The record types come from the shared headers and the file's own typedefs (flat structs, nested unions/structs, natural alignment); the size is the
# asserted one (STATIC_ASSERT(sizeof(T) == N, ...), PS1_LAYOUT(T, N)) when there is one. Not a C parser: a type it cannot lay out has no size.
CALLEE_NEED = {
    # callee: {argument index (0-based): (bytes the callee touches through it, source of the fact)}
    "Position_add_rotated_offset": {0: (6, "stage_sounds.c: Math_round_fixed_to_s16(fix, pos) writes pos[0..2] (m7-swarm14 r1a 2, r1a 3)"),
                      1: (12, "stage_sounds.c: fix[0..2] += off[0..2], then Math_round_fixed_to_s16 reads them (m7-swarm14 r1a 2, r1a 3)")},
    "Math_round_fixed_to_s16": {0: (12, "stage_sounds.c: reads arg0[0..2], three words (m7-swarm13 r1b 3)"),
                      1: (6, "stage_sounds.c: writes arg1[0..2], three halfwords (m7-swarm13 r1b 3)")},
    "Bearing_turn_quadrant": {1: (8, "pool_bearing: reads a halfword at its second argument + 6 (m7-swarm14 r1b 2)")},
    "Nearobj_append_single": {0: (8, "nearobj_table.c: copies the 8 bytes at a (NearSrc8) into the table (read of the source)"),
                      5: (8, "nearobj_table.c: reads and writes the word at f + 4 (m7-swarm13 r1b 1)")},
    "Nearobj_append_pair": {0: (8, "nearobj_table.c: two-record variant, the 8 bytes at a"), 2: (8, "nearobj_table.c: the 8 bytes at a2"),
                      7: (8, "nearobj_table.c: reads and writes the word at f + 4 (as Nearobj_append_single)")},
    "Offset_rotate_y": {0: (16, "stage_sounds.c: `*(VECTOR *)out = r`, four words (m7-swarm14 r1a 2: the VECTOR out of Position_add_rotated_offset)")},
    "Math_rotate_point_about_pivot": {1: (12, "stage_sounds.c: reads and writes a->vx, vy, vz"), 2: (12, "stage_sounds.c: reads b->vx, vy, vz")},
}
_SCALAR_ALIGN = {1: 1, 2: 2, 4: 4}
_AGG_ALIGN = {"StgPos": 2, "SVECTOR": 2, "StgPos32": 4, "VECTOR": 4, "MATRIX": 4}


def _bclose(text, open_):
    """Index of the `}` that matches the `{` at `open_`, or -1."""
    depth = 0
    for i in range(open_, len(text)):
        depth += (text[i] == "{") - (text[i] == "}")
        if depth == 0:
            return i
    return -1


class TypeDB:
    """Record types: name -> {'size', 'align', 'members': {name: (type, count or None, offset, size)}}, `partial` (names whose true size is unknown)."""

    def __init__(self):
        self.t, self.partial, self.asserted, self.mismatch = {}, set(), {}, []

    # -- reading --
    def add_text(self, text):
        text = strip_comments(text)
        for m in re.finditer(r"\bSTATIC_ASSERT\s*\(\s*sizeof\s*\(\s*(\w+)\s*\)\s*==\s*(0[xX][0-9A-Fa-f]+|\d+)[uUlL]*\s*,\s*(\w+)\s*\)", text):
            self.asserted[m.group(1)] = int(m.group(2), 0)
            if "partial" in m.group(3):
                self.partial.add(m.group(1))
        for m in re.finditer(r"\bPS1_LAYOUT\s*\(\s*(\w+)\s*,\s*(0[xX][0-9A-Fa-f]+|\d+)[uUlL]*\s*\)", text):
            self.asserted[m.group(1)] = int(m.group(2), 0)
        for m in re.finditer(r"\btypedef\s+(struct|union)(?:\s+\w+)?\s*\{", text):
            close = _bclose(text, m.end() - 1)
            if close < 0:
                continue
            nm = re.match(r"\s*(\w+)\s*;", text[close + 1:])
            if not nm:
                continue
            lay = self.layout(text[m.end():close], m.group(1) == "union")
            if lay:
                self.t[nm.group(1)] = lay
        for name, size in self.asserted.items():          # the asserted size is the type's size (a type that did not lay out gets no members)
            if name in self.t:
                if self.t[name]["size"] != size:
                    self.mismatch.append((name, self.t[name]["size"], size))
                    self.t[name]["bad"] = True                      # the computed layout disagrees with the asserted size: its member offsets are not trusted
                self.t[name]["size"] = size

    def size_of(self, ty):
        if ty in self.t:
            return self.t[ty]["size"]
        if ty in SIZE:
            return SIZE[ty]
        return self.asserted.get(ty)

    def align_of(self, ty):
        if ty in self.t:
            return self.t[ty]["align"]
        if ty in _AGG_ALIGN:
            return _AGG_ALIGN[ty]
        return _SCALAR_ALIGN.get(SIZE.get(ty), 4)

    def complete(self, ty):
        """A record type whose size is the whole object (not a scalar, not a partial prefix of a bigger record)."""
        return ty in self.t and ty not in self.partial and self.t[ty]["size"] is not None

    def layout(self, body, is_union):
        """(size, align, members) of a struct/union body, or None when something in it has no known size."""
        members, off, align, size = {}, 0, 1, 0
        for stmt in split_top(body, ";"):
            stmt = stmt.strip()
            if not stmt:
                continue
            nested = re.match(r"(struct|union)(?:\s+\w+)?\s*\{", stmt)
            if nested:
                close = _bclose(stmt, nested.end() - 1)
                inner = self.layout(stmt[nested.end():close], nested.group(1) == "union")
                if not inner:
                    return None
                tname = None
                decls = [d.strip() for d in stmt[close + 1:].split(",") if d.strip()]
                if not decls:                                              # anonymous: its members join this one's
                    decls = [None]
                for d in decls:
                    a = inner["align"]
                    o = 0 if is_union else (off + a - 1) // a * a
                    if d is None:
                        for k, v in inner["members"].items():
                            members[k] = (v[0], v[1], o + v[2], v[3])
                    else:
                        nm = re.match(r"(\w+)\s*((?:\[[^\]]*\])*)$", d)
                        if not nm:
                            return None
                        cnt = self.count(nm.group(2))
                        if cnt is False:
                            return None
                        tname = f"{nm.group(1)}#{len(self.t)}"
                        self.t[tname] = inner
                        sz = inner["size"] * (cnt or 1)
                        members[nm.group(1)] = (tname, cnt, o, sz)
                        o2 = o + sz
                        off, size, align = (off if is_union else o2), max(size, o2), max(align, a)
                        continue
                    size = max(size, o + inner["size"])
                    off, align = (off if is_union else o + inner["size"]), max(align, a)
                continue
            m = re.match(r"((?:const\s+|volatile\s+)*)(?:struct\s+|union\s+|enum\s+)?(\w+)\s+(.*)$", stmt, re.S)
            if not m:
                return None
            ty = m.group(2)
            for d in split_top(m.group(3)):
                x = re.fullmatch(r"\s*(\*+)?\s*(\w+)\s*((?:\[[^\]]*\]\s*)*)(?::\s*\d+)?\s*", d)
                if not x:
                    return None
                if x.group(1):
                    esz, ea, tyd = 4, 4, "ptr"
                else:
                    esz, ea, tyd = self.size_of(ty), self.align_of(ty), ty
                cnt = self.count(x.group(3))
                if esz is None or cnt is False:
                    return None
                o = 0 if is_union else (off + ea - 1) // ea * ea
                sz = esz * (cnt or 1)
                members[x.group(2)] = (tyd, cnt, o, sz)
                off, size, align = (off if is_union else o + sz), max(size, o + sz), max(align, ea)
        size = (size + align - 1) // align * align
        return {"size": size, "align": align, "members": members}

    def count(self, dims):
        """Element count of `[N][M]...`: None for no dimension, False for one that is not a plain constant."""
        dims = re.findall(r"\[([^\]]*)\]", dims)
        n = None
        for d in dims:
            d = d.strip()
            if not re.fullmatch(r"0[xX][0-9A-Fa-f]+|\d+", d):
                return False
            n = (n or 1) * int(d, 0)
        return n


_typedb_cache = {}


def typedb(file_text):
    """The shared headers' record types plus the file's own typedefs."""
    root = _root()
    key = os.path.realpath(root)
    if key not in _typedb_cache:
        db = TypeDB()
        for d in ("include", "include/ovl"):
            p = os.path.join(root, d)
            for fn in sorted(os.listdir(p)) if os.path.isdir(p) else []:
                if fn.endswith(".h"):
                    db.add_text(open(os.path.join(p, fn), errors="replace").read())
        _typedb_cache[key] = db
    base = _typedb_cache[key]
    db = TypeDB()
    db.t, db.partial, db.asserted = dict(base.t), set(base.partial), dict(base.asserted)
    db.add_text(file_text)
    return db


class ExtentWalker(FieldWalker):
    """Check 3d over one normalised function text; `run()` returns the hits as strings."""

    def __init__(self, text, raw, sizes, by, fields, defines, db):
        FieldWalker.__init__(self, text, raw, sizes, by, fields, defines)
        self.db, self.found = db, []
        self.sizes = dict(sizes)
        for name, rec in db.t.items():
            if "#" not in name:
                self.sizes[name] = rec["size"]
        self.arrays = {}
        brace = text.find("{")
        self.params = {name for _, ds in decl_stmts(text[:brace + 1]) if brace >= 0 for name, _, _, _ in ds}
        # view locals: a pointer assigned exactly once, from the address of a record's member or from a parameter/local pointer (`T *s0 = (T *)((u8 *)arg0 + 0x348);`),
        # never stepped or address-taken: its type's size is the claim about the object. A pointer into a global table, a call result or a walking pointer is not one.
        self.view_locals = set()
        all_names = {name for _, ds in decl_stmts(text) for name, _, _, _ in ds}
        ptr_names = {name for _, ds in decl_stmts(text) for name, stars, arr, _ in ds if stars and not arr}
        for name in ptr_names:
            asg = re.findall(r"(?<![\w>.&])" + re.escape(name) + r"\s*=(?!=)([^;]*);", text)
            if len(asg) != 1 or re.search(r"(?<![\w>.])" + re.escape(name) + r"\s*(?:\+\+|--|[-+*/%&|^]=|<<=|>>=)|(?:\+\+|--)\s*" + re.escape(name) + r"\b|&\s*" + re.escape(name) + r"\b(?!\s*(?:->|\.|\[))", text):
                continue
            try:
                node = Parser(asg[0]).parse()
            except PErr:
                continue
            while node.k in ("cast", "post") or (node.k == "bin" and node.v in ("+", "-")):
                node = node.kids[0]
            if node.k == "mem" or (node.k == "un" and node.v == "&" and node.kids[0].k == "mem") or (node.k == "id" and node.v in all_names):
                self.view_locals.add(name)
        # array locals: name -> (element type, total bytes)
        for m in re.finditer(r"(?<![\w>.])(\w+)\s+(\w+)\s*((?:\[\s*(?:0[xX][0-9A-Fa-f]+|\d+)\s*\]\s*)+)\s*[;=,]", text):
            esz = db.size_of(m.group(1))
            cnt = db.count(m.group(3))
            if esz and cnt and m.group(1) not in KEYWORDS:
                self.arrays[m.group(2)] = (m.group(1), esz * cnt)

    # -- the extent of a pointer expression --
    def lv(self, n):
        """(type, size) of the object an lvalue expression names, else None."""
        k = n.k
        if k == "id":
            if n.v in self.arrays:
                return self.arrays[n.v][0], self.arrays[n.v][1]
            d = self.declared.get(n.v)
            if d and d[1] == 0:
                sz = self.db.size_of(d[0])
                return (d[0], sz) if sz else None
            if d and d[1] == 1:
                return "ptr", 4
            return None
        if k == "mem":
            base = n.kids[0]
            if n.v[0] == "->":
                p = self.pinfo(base)
                ty = p[0] if p else None
            else:
                b = self.lv(base)
                ty = b[0] if b else None
            rec = self.db.t.get(ty) if ty else None
            mem = rec["members"].get(n.v[1]) if rec and not rec.get("bad") else None
            if not mem:
                return None
            return (mem[0], mem[3])
        if k == "un" and n.v == "*":
            p = self.pinfo(n.kids[0])
            if p and p[0]:
                sz = self.db.size_of(p[0]) or (1 if p[0] in BYTE1 else None)
                return (p[0], sz) if sz else None
        return None

    def is_array_member(self, n):
        if n.k == "id":
            return n.v in self.arrays
        if n.k != "mem":
            return False
        base = n.kids[0]
        ty = None
        if n.v[0] == "->":
            p = self.pinfo(base)
            ty = p[0] if p else None
        else:
            b = self.lv(base)
            ty = b[0] if b else None
        rec = self.db.t.get(ty) if ty else None
        mem = rec["members"].get(n.v[1]) if rec and not rec.get("bad") else None
        return bool(mem and mem[1] is not None)

    def elem_type_of_array(self, n):
        if n.k == "id":
            return self.arrays[n.v][0]
        base = n.kids[0]
        ty = self.pinfo(base)[0] if n.v[0] == "->" else self.lv(base)[0]
        return self.db.t[ty]["members"][n.v[1]][0]

    def esize(self, ty):
        return 1 if ty in BYTE1 else self.db.size_of(ty)

    def pinfo(self, n):
        """(pointee type, ext) of a pointer-valued expression; (None, None) when nothing is known. ext: bytes up to the end of the object, or None."""
        k = n.k
        if k == "id":
            if n.v in self.arrays:
                return self.arrays[n.v][0], self.arrays[n.v][1]
            d = self.declared.get(n.v)
            if d and d[1] == 1:
                # a LOCAL of a complete record type is the view the function formed (its size is the claim); a parameter's type may be a head of a bigger record
                return d[0], (self.db.t[d[0]]["size"] if self.db.complete(d[0]) and n.v in self.view_locals else None)
            return None, None
        if k == "un" and n.v == "&":
            l = self.lv(n.kids[0])
            return (l[0], l[1]) if l else (None, None)
        if k == "mem" and self.is_array_member(n):               # an array member decays to a pointer to its first element
            l = self.lv(n)
            return (self.elem_type_of_array(n), l[1]) if l else (None, None)
        if k == "cast":
            ty, stars = n.v
            inner = self.pinfo(n.kids[0])
            if stars != 1:
                return None, None
            return ty, (None if ty in self.db.partial else inner[1])
        if k == "post":
            return self.pinfo(n.kids[0])
        if k == "bin" and n.v in ("+", "-"):
            p, other = self.pinfo(n.kids[0]), n.kids[1]
            if p[0] is None and p[1] is None and n.v == "+":
                p, other = self.pinfo(n.kids[1]), n.kids[0]
            if p[0] is None and p[1] is None:
                return None, None
            if p[1] is None:
                return p[0], None
            kv, es = self.cval(other), self.esize(p[0])
            if kv is None or not es:
                return p[0], None
            return p[0], p[1] + (-kv if n.v == "+" else kv) * es
        return None, None

    def field_view(self, n):
        """True when the pointer expression is rooted at `&member` (`(u16 *)&rec->f`, `(u8 *)&rec->f + 4`): checks 3 and 3c judge those (a tagged adjacent-field view is allowed)."""
        while n.k in ("cast", "post") or (n.k == "bin" and n.v in ("+", "-")):
            n = n.kids[0]
        return n.k == "un" and n.v == "&" and n.kids[0].k == "mem"

    def width(self, ty):
        return self.esize(ty) if ty else None

    def hit(self, n, msg):
        self.found.append(f"`{self.src[n.s:n.e]}` {msg}")

    # -- the walk --
    def visit(self, n, chain, cond):
        k = n.k
        if k == "sizeof":
            return
        if k == "un" and n.v == "*":
            ty, ext = self.pinfo(n.kids[0])
            w = self.width(ty)
            if ext is not None and w and ext < w and not self.field_view(n.kids[0]):
                self.hit(n, f"accesses {w} byte(s) but the object it points into has {ext} left from there (negative: the pointer is already past the end)")
        elif k == "idx":
            ty, ext = self.pinfo(n.kids[0])
            w, i = self.width(ty), self.cval(n.kids[1])
            if ext is not None and w and i is not None and ext - i * w < w and not self.field_view(n.kids[0]):
                self.hit(n, f"accesses element {i} of {w} byte(s) with {ext} byte(s) left in the object")
        elif k == "mem" and n.v[0] == "->":
            ty, ext = self.pinfo(n.kids[0])
            rec = self.db.t.get(ty) if ty else None
            mem = rec["members"].get(n.v[1]) if rec and not rec.get("bad") else None
            if mem and ext is not None and mem[2] + mem[3] > ext:
                self.hit(n, f"member `{n.v[1]}` of `{ty}` ends at offset {mem[2] + mem[3]}, the object has {ext} byte(s) from here")
        elif k == "cast" and n.v[1] == 1:
            ty = n.v[0]
            ext = self.pinfo(n.kids[0])[1]
            if ext is not None and self.db.complete(ty) and self.db.t[ty]["size"] > ext and not self.field_view(n.kids[0]):
                self.hit(n, f"is a view of {self.db.t[ty]['size']:#x} bytes (`{ty}`) over an object with {ext:#x} byte(s) from here: form the view from the enclosing record")
        elif k == "call" and n.kids[0].k == "id" and n.kids[0].v in CALLEE_NEED:
            for idx, (need, why) in CALLEE_NEED[n.kids[0].v].items():
                if idx + 1 >= len(n.kids):
                    continue
                arg = n.kids[idx + 1]
                ext = self.pinfo(arg)[1]
                if ext is not None and ext < need:
                    self.hit(arg, f"is argument {idx} of {n.kids[0].v}, which touches {need} byte(s) through it ({why}); the object has {ext}")
        for c in n.kids:
            self.visit(c, False, cond)

    def run(self):
        FieldWalker.run(self)
        return self.found


# Check 10's ruled sites: (repo path, function, the exact declaration line) -> the ruling. Only an entry here passes check 10; any other
# empty-paren declaration of a function the file defines with parameters is still a hit (m7-mainname34 r1, orchestrator 2026-11-25 20:40).
RULED_EMPTY_PAREN = {
    ("src/ovl/st0e/ruins_actors.c", "St0e_step_cardon_scene_actor", "void St0e_step_cardon_scene_actor();"):
        "user 2026-11-01 (stagesingle1/4 r1, docs/lane-rules-promotion.md [M7]): the fewer-arguments call from St0e_init_scene_actor is allowed "
        "because St0e_step_cardon_scene_actor (was func_801021D4) never reads its second and third parameters",
}


def ruled_empty_paren(path, name, decl):
    """The ruling that allows `decl` (an empty-paren declaration of `name`) in the file `path`, or None."""
    if not path:
        return None
    path = path.replace("\\", "/")
    for (rp, rn, rd), why in RULED_EMPTY_PAREN.items():
        if rn == name and rd == decl.strip() and (path == rp or path.endswith("/" + rp)):
            return why
    return None


def lint(orig, new, funcs=None, overlay=True, path=None, *, declarations_only=False, repeats=False):
    """The list of problem strings for the functions `funcs` (None: all) of `new`; lines of `orig` are not new. A problem found
    twice is listed once, with `repeats` as often as it is found."""
    import xdeclcheck
    # Keep the branch locations before xdeclcheck's declaration-only pass masks the directives and bodies.
    old_pairs, new_pairs = xdeclcheck.split_prototypes(orig), xdeclcheck.split_prototypes(new)
    if declarations_only:
        orig, new = xdeclcheck.declaration_text(orig), xdeclcheck.declaration_text(new)
    orig_lines = set(l.strip() for l in orig.splitlines())
    added = [l for l in new.splitlines() if l.strip() and l.strip() not in orig_lines]
    if funcs is None and orig:        # every function that is new or changed against ORIG
        old_bodies = {m.group(0) for m in BODY.finditer(orig)}
        bodies = {m.group(1): m.group(0) for m in BODY.finditer(new) if m.group(0) not in old_bodies}
    else:
        bodies = {m.group(1): m.group(0) for m in BODY.finditer(new) if funcs is None or m.group(1) in funcs}
    hits = []
    sizes, hfields = header_fields()
    fields = dict(hfields)
    by = {k: dict(v) for k, v in BY_STRUCT.items()}          # struct name -> {field: size}: the shared record headers, the headers the file includes, the file's own typedefs
    include_structs(new, sizes, by)
    for k, v in parse_structs(new, sizes, by).items():      # the file's own record types
        fields[k] = min(fields.get(k, v), v)
    types = seen_types(new)
    _type_words.clear()
    _type_words.update(types)
    _type_words.update(re.findall(r"\btypedef\b[^;{}]*?\b(\w+)\s*;", new))
    _norm_cache.clear()
    _decl_cache.clear()

    # 1. declarations without a prototype: `void f();`; a statement (`return f();`, `else f();`, `do f();`) is a call, no declaration
    #    (m7-checkhard4 #3: st00_Stg_tile_trigger_wait.c's `return same();` beside `static int same(void)`)
    for l in added:
        m = re.match(r"\s*(?!(?:return|else|do|case|goto)\b)(?:extern\s+)?[A-Za-z_][\w\s\*]*?\b(\w+)\s*\(\s*\)\s*;", l)
        if m and not ruled_empty_paren(path, m.group(1), l):        # the same ruled sites as check 10
            hits.append(f"{m.group(1)}: declared without parameters `{l.strip()}`: give the full prototype (`(void)` if it takes none), "
                        "exactly the C definition's when there is one")

    # 11. a file-local declaration of Player_work in an overlay: plwork.h declares `Player_work` (an overlay file includes it); never declare it again, whatever the type.
    # Whole declaration statements (comments gone, any line breaks, every comma declarator); one that also stands in ORIG is not new.
    if overlay:
        old_decls = set(player_decls(orig))
        for d in player_decls(new):
            if d not in old_decls:
                hits.append(f"Player_work: declared again `{d}`: Player_work is declared by plwork.h (include it, it is in every overlay file already) and reached "
                            "through `PL_WORK *pl = (PL_WORK *)Player_work;`; delete this declaration")

    # 7. two declarations of one function or extern in a file, one of them new (count in NEW above the count in ORIG); a function pointer
    #    `extern s32 (*name)(...);` is not read: it declares no function `s32`
    STMT_KW = {"return", "else", "if", "while", "for", "switch", "case", "do", "sizeof", "goto", "break", "continue"}
    DECL = re.compile(r"^(?:extern\s+)?[A-Za-z_][\w\s\*]*?\b(?!(?:return|else|if|while|for|switch|case|sizeof|do)\b)([A-Za-z_]\w*)\s*(?:\((?!\s*\*)[^;{}]*\)|\[[^\]]*\])\s*;\s*$|^extern\s+[\w\s\*]+?\b(\w+)\s*;\s*$", re.M)

    def decl_lines(text, pairs):
        out = {}
        for i, l in enumerate(xdeclcheck.without_asm_labels(text).splitlines()):
            m = DECL.match(l)
            if m and m.group(1) == "__attribute__" and l.split()[0] == "typedef":
                continue                                        # `typedef float Vec __attribute__((vector_size(16)));` declares a type; its attribute has no name
            if m and not STMT_KW & set(re.findall(r"\w+", re.split(r"[(\[]", l)[0])):    # `return Card_probe(x);` at column 0 is a statement
                out.setdefault(m.group(1) or m.group(2), []).append(i + 1)
        return {name: lines for name, lines in out.items() if lines != pairs.get(name)}

    nd, od = decl_lines(new, new_pairs), decl_lines(orig, old_pairs)
    for fn, lines in nd.items():
        if len(lines) > 1 and len(lines) > len(od.get(fn, [])):
            hits.append(f"{fn}: declared {len(lines)} times (lines {', '.join(map(str, lines))}): keep one, above the first use (move an existing one up, do not add a second)")

    # 2. a scalar extern whose address is taken / indexed / cast: it must be an array of its real extent
    scalars = {}
    for l in added:
        m = re.match(r"\s*extern\s+([A-Za-z_][\w\s]*?)\s+(D_[0-9A-Fa-f]+)\s*;", l)
        if m:
            scalars[m.group(2)] = m.group(1)
    nbodies = {fn: normalize(b).n for fn, b in bodies.items()}      # checks 2, 3, 5 and 6 match the normal form too
    for fn, b in nbodies.items():
        for d in scalars:
            if addr_taken(b, d) or re.search(r"\b" + d + r"\s*\[", b):
                hits.append(f"{fn}: `extern {scalars[d]} {d};` is one scalar but its address is used: declare the real storage as an array "
                            f"(`extern u8 {d}[];`, or the record type's array) and pass the array")

    # 3. a view wider than the field it starts at: `(T *)&rec->fNN`, or indexed past it (the index evaluated when it is a constant)
    VIEW = re.compile(r"\(\s*([A-Za-z_]\w*)\s*\*+\s*\)\s*&\s*(?:\(\s*\(\s*(\w+)\s*\*\s*\)\s*\w+\s*\)|(\w+))\s*->\s*(\w+)(\)\s*\[([^\]]*)\])?")
    defines = {m.group(1): m.group(2) for m in re.finditer(r"^[ \t]*#[ \t]*define[ \t]+(\w+)[ \t]+((?:0[xX][0-9A-Fa-f]+|\d+)[uUlL]*)[ \t]*$", new, re.M)}
    for fn, b in nbodies.items():
        walker = FieldWalker(b, bodies[fn], sizes, by, fields, defines)
        walker.src = ""
        for dty, ds in decl_stmts(b):
            for name, stars, arr, _ in ds:
                walker.declared[name] = (dty, 0 if arr else stars)
        for m in VIEW.finditer(b):
            if m.group(2):
                fld = by.get(m.group(2), {}).get(m.group(4))
            else:
                fld = walker.field_size(m.group(3), m.group(4))
            view = sizes.get(m.group(1))
            if not fld:
                continue
            idx_bad = False
            if m.group(5):
                walker.src = m.group(6)
                k = walker.cval(N("expr", (), None, 0, len(m.group(6))))
                idx_bad = k is None or k * (view or 1) >= fld
            if (view and view > fld) or idx_bad:
                hits.append(f"{fn}: `{m.group(0).rstrip('[').rstrip()}` reads past the field `{m.group(4)}` ({fld} bytes): base the view on the "
                            f"enclosing record, `(T *)((u8 *)rec + 0xOFF) /* PS1-layout */`")
        for m in re.finditer(r"\(\s*([A-Za-z_]\w*)\s*\*+\s*\)\s*&\s*(D_[0-9A-Fa-f]+)\b(?!\s*\[)", b):
            decl = re.search(r"extern\s+(\w+)\s+" + m.group(2) + r"\s*;", new)
            if decl and sizes.get(decl.group(1), 99) < sizes.get(m.group(1), 0) and m.group(2) not in scalars:
                hits.append(f"{fn}: `{m.group(0)}` reads more than the declared `{decl.group(1)} {m.group(2)}`: use its enclosing buffer "
                            "(for Player_work: `PL_WORK *pl = (PL_WORK *)Player_work;` and its named field) or declare the real storage as an array")

    # 3c. a pointer taken from a field's address (`p = &r->sub;`, `(u8 *)&r->f10`) and then offset or indexed past that field's size (the expression walker above)
    for fn, b in nbodies.items():
        if not re.search(r"&\s*\w+\s*(?:->|\.)\s*\w+", b):
            continue
        try:
            found = FieldWalker(b, bodies[fn], sizes, by, fields, defines).run()
        except Exception as e:                       # a text the walker cannot read must not stop `finish`: say so, do not guess
            print(f"WARN {fn}: check 3c skipped, internal error ({type(e).__name__}: {e})", file=sys.stderr)
            continue
        for what, fld, off, size in found:
            hits.append(f"{fn}: `{what}` reaches offset {off} of the field `{fld}` ({size} bytes): a pointer taken from a field's address must not leave "
                        f"that field; use a view of the enclosing record, `(T *)((u8 *)rec + 0xOFF) /* PS1-layout */` with `PS1_LAYOUT(T, size)`")

    # 3d. (run 15) the extent of what a pointer, view or call argument covers (ExtentWalker above)
    db = typedb(new)
    for fn, b in nbodies.items():
        try:
            found = ExtentWalker(b, bodies[fn], sizes, by, fields, defines, db).run()
        except Exception as e:
            print(f"WARN {fn}: check 3d skipped, internal error ({type(e).__name__}: {e})", file=sys.stderr)
            continue
        for what in found:
            hits.append(f"{fn}: [3d] {what}")

    # 4. left shift of a signed/narrow variable or field (promotes to signed int: negative or too large is undefined)
    pw = plwork_fields()
    for fn, b in bodies.items():
        for h in shift_hits(fn, b, types):
            hits.append(h)
        # 4b. Player_work through a PL_WORK view or constant PLW_U8 access
        hits.extend(pw_hits(fn, b, pw))

    # 5. the address of a record's first byte member (or of a small field cast to bytes) passed to a callee
    def calls(b):
        """(callee, argument text) of every call in `b`, balanced parentheses."""
        for m in re.finditer(r"\b(\w+)\s*\(", b):
            if m.group(1) in ("sizeof", "if", "while", "for", "switch", "return"):
                continue
            depth, i = 1, m.end()
            while i < len(b) and depth:
                depth += (b[i] == "(") - (b[i] == ")")
                i += 1
            yield m.group(1), b[m.end():i - 1]

    for fn, b in nbodies.items():
        for callee, args in calls(b):
            # This callee indexes three elements of each argument. A scalar cast
            # (including one tagged PS1-layout) cannot supply array storage.
            if callee == "Math_round_fixed_to_s16" and re.search(
                    r"\(\s*(?:(?:const|volatile)\s+)*s(?:16|32)\s*(?:(?:const|volatile)\s+)*\*\s*\)"
                    r"|\bPS1_P\s*\(\s*s(?:16|32)\s*,", args):
                hits.append(f"{fn}: [3e] `Math_round_fixed_to_s16({args})` has a scalar-pointer cast argument: pass real array storage "
                            "(`StgMotionArr` / `StgPosArr` / `StgPos32Arr` `.values`, or a local array); "
                            "PS1-layout does not establish an array's extent")
            for a in re.finditer(r"(?:^|,)\s*(?:\(\s*(?:u8|void|s8)\s*\*\s*\)\s*)?&\s*(\w+)\s*->\s*(f00|f0)\b", args):
                hits.append(f"{fn}: `{callee}(... &{a.group(1)}->{a.group(2)} ...)` passes the address of the record's first BYTE member to a callee that takes the "
                            f"record: pass `(u8 *){a.group(1)}`")
            for a in re.finditer(r"(?:^|,)\s*\(\s*(?:u8|void)\s*\*\s*\)\s*&\s*(\w+)\s*->\s*(f[0-9A-Fa-f]+)\b", args):
                fld = fields.get(a.group(2))
                # Table_lookup_entry_stage forwards its second argument unchanged to Table_lookup_entry, which only compares *key.
                # Require the field address to be the whole second argument, with no offset or nested call.
                if (callee == "Table_lookup_entry_stage" and fld == 1
                        and a.start() == len(split_top(args)[0]) and a.end() == len(args.rstrip())):
                    continue
                if fld and fld < 8 and a.group(2) not in ("f00", "f0"):
                    hits.append(f"{fn}: `{callee}(... (u8 *)&{a.group(1)}->{a.group(2)} ...)` passes a {fld}-byte field's address as a byte pointer: if the "
                                f"callee reads more than {fld} bytes from it, pass `(u8 *){a.group(1)} + 0xOFF /* PS1-layout */`")

    # 6. an array indexed past its declared extent, and a pointer run one past the end and dereferenced
    extents = {}
    for m in re.finditer(r"^\s*(?:extern\s+)?(?!return\b)[A-Za-z_][\w\s\*]*?\b(D_[0-9A-Fa-f]+)\s*\[\s*(0x[0-9A-Fa-f]+|\d+)\s*\]\s*;", new, re.M):  # not `return D_x[0];`
        extents[m.group(1)] = int(m.group(2), 0)
    for fn, b in nbodies.items():
        for d, n in extents.items():
            for m in re.finditer(r"\b" + d + r"\s*\[\s*(0x[0-9A-Fa-f]+|\d+)\s*\]", b):
                if int(m.group(1), 0) >= n:
                    hits.append(f"{fn}: `{m.group(0)}` is past the declared extent {n} of `{d}`: declare the real extent, or address the bytes after it through the "
                                f"PS1 arena (`*PS1_P(u8, PS1_A(...) + off) /* PS1-layout */`)")
            for p in re.finditer(r"\b(\w+)\s*=\s*" + d + r"\s*;", b):
                var = p.group(1)
                loop = re.search(r"\bdo\s*\{.*?\b" + var + r"\s*\+\+.*?\}\s*while\s*\([^;]*\)\s*;", b[p.end():], re.S)
                if loop:
                    after = b[p.end() + loop.end():]
                    if re.search(r"\b" + var + r"\s*->|\*\s*" + var + r"\b|\b" + var + r"\s*\[", after):
                        hits.append(f"{fn}: `{var}` runs over `{d}` ({n} elements) in a do/while and is dereferenced after the loop: that is one past the end (undefined); "
                                    f"address the byte after the array through the PS1 arena, `*PS1_P(u8, PS1_A({var})) = ... /* PS1-layout */`")
    # 10. an old-style `f();` declaration of a function this file defines with parameters (the declaration hides every call's argument mismatch)
    for m in re.finditer(r"^(?:extern\s+)?[A-Za-z_][\w\s\*]*?\b(?!(?:return|else)\b)([A-Za-z_]\w*)\s*\(\s*\)\s*;", new, re.M):
        d = re.search(r"^[A-Za-z][^;{}\n]*\b" + m.group(1) + r"\s*\(\s*(?!void\s*\))[^;{}()][^;{}]*\)\s*\{", new, re.M)
        if d and m.group(1) in bodies and not ruled_empty_paren(path, m.group(1), m.group(0)):
            hits.append(f"{m.group(1)}: declared `{m.group(1)}()` (no prototype) but defined with parameters: replace the declaration by the definition's prototype, above its first call")

    # 8. a macro or an expression that builds a view at a byte offset of a record without the PS1-layout tag (CLAUDE.md C7)
    nl = new.splitlines()
    added_idx = added_indices(orig, new)            # the lines new at their place (run 10: not "the line text is absent from ORIG")
    for i, l in enumerate(nl):
        if i not in added_idx or "PS1-layout" in l or (i and "PS1-layout" in nl[i - 1] and nl[i - 1].lstrip().startswith(("/*", "//"))):
            continue
        view = re.search(r"\*\s*\(\s*[su](?:8|16|32)\s*\*\s*\)\s*\(\s*\(\s*u8\s*\*\s*\)\s*\(?(\w+)\)?\s*\+\s*0x[0-9A-Fa-f]+", l)
        if view and not shown_bytes(new, i, view.group(1)) or \
           re.search(r"#define\s+\w+\([^)]*\)\s*\(\*\s*\(\s*\w+\s*\*\s*\)\s*\(\(u8 \*\)", l):
            hits.append(f"line {i + 1}: `{l.strip()[:90]}` builds a record view at a byte offset without the `/* PS1-layout */` tag: add it (and say what the view spans)")
    # 8b. (run 10) the same through a byte pointer: `(u8 *)NAME + CONST`, `((u8 *)NAME)[CONST]`, `P[CONST]`, `P + CONST` (P a `u8 *` / `s8 *` into a record)
    for ln, txt, what in view_hits(new, added_idx):
        where = ("the tag on this line does not follow this view: a tag covers the view it comes right after (or every view of the line's last argument), so put `/* PS1-layout */` after this one"
                 if "PS1-layout" in txt else "add it to the line (or a `/* PS1-layout: ... */` comment above that names the offsets of the whole run of statements)")
        hits.append(f"line {ln}: `{txt[:90]}` offsets a byte view of a record (`{what}`) without the `/* PS1-layout */` tag: {where}, unless the pointer is a table, a string or a buffer")
    for ln, why in buffer_mark_hits(new, added_idx):
        hits.append(f"line {ln}: {why}")
    return hits if repeats else list(dict.fromkeys(hits))


SELFTEST_PRELUDE = """
typedef signed short s16; typedef unsigned short u16; typedef unsigned char u8; typedef signed int s32; typedef unsigned int u32;
typedef struct { s16 x; s16 y; s16 z; s16 w; } StgPos;
typedef struct { s32 x; s32 y; s32 z; s32 w; } StgPos32;
typedef struct { u8 pad0[0x14]; StgPos pos; StgPos32 fix; } Mv;
STATIC_ASSERT(sizeof(Mv) == 0x2C, mv_size);
typedef struct { u8 pad0[0x1C]; s32 f1C; u8 pad20[0x4C0]; u8 f4E0[0x14]; u32 f4F4; } Rec;
STATIC_ASSERT(sizeof(Rec) == 0x4F8, rec_size);
typedef struct { u8 pad0[0xC]; u8 fC[8]; u32 f14; } Timer;
PS1_LAYOUT(Timer, 0x18);
typedef struct { u8 pad0[0x40]; } Sub;
PS1_LAYOUT(Sub, 0x40);
typedef struct { u8 pad0[0x22]; s16 f22; } Cursor;
PS1_LAYOUT(Cursor, 0x24);
typedef struct { u8 pad0[0x18]; } Spawn;
PS1_LAYOUT(Spawn, 0x18);
void Nearobj_append_single(u8 *, s32, s32, s32, s32, u8 *, s32, s32, s32);
void Math_round_fixed_to_s16(s32 *, s16 *);
void Position_add_rotated_offset(s16 *, s32 *);
s32 Bearing_turn_quadrant(StgPos *, u8 *, s16, s32);
"""

# (name, function text, expected number of hits: 0 or "some"[, the substring that picks the hits; default "[3d]"])
CHECK2 = "is one scalar but its address is used"
SELFTEST_CASES = [
    # waves 13 and 14: the reviewer-found extent sites (before their fixes) and their fixed forms
    ("w13 st09 (u8 *)g + 0x14 as Nearobj_append_single arg 5 over a 0x18 view",
     "void f(Rec *arg0) { Timer *g = (Timer *)((u8 *)arg0 + 0x328); Nearobj_append_single((u8 *)g + 0xC, 0x50, 0, 0, 0, (u8 *)g + 0x14, 0, 0, 0); }", 1),
    ("w13 st09 a halfword at (u8 *)s0 + 0x44 of a 0x40 view",
     "void f(Rec *arg0) { Sub *s0 = (Sub *)((u8 *)arg0 + 0x348); *(s16 *)((u8 *)s0 + 0x44) = 0; }", 1),
    ("w13 st04 (s32 *)&arg0->f1C as Math_round_fixed_to_s16 arg 0 (3 words)",
     "void f(Rec *arg0, Mv *m) { Math_round_fixed_to_s16((s32 *)&arg0->f1C, &m->pos.x); }", 2),
    ("w13 st13 &m->fix.x and &m->pos.x",
     "void f(Mv *m) { Math_round_fixed_to_s16(&m->fix.x, &m->pos.x); }", 2),
    ("w14 st17 (Cursor *)arg0->f4E0 over a 0x14 array",
     "void f(Rec *arg0) { Cursor *c = (Cursor *)arg0->f4E0; c->f22 = 0; }", 1),
    ("w14 st17 &sp18.x and &sp20.x (Position_add_rotated_offset arguments)",
     "void f(void) { StgPos sp18; StgPos32 sp20; Position_add_rotated_offset(&sp18.x, &sp20.x); }", 2),
    ("w14 st10 (u8 *)t + 0x1C as Bearing_turn_quadrant arg 1 over a 0x20 view",
     "void f(Rec *arg0, StgPos *p) { Sub *t = (Sub *)((u8 *)arg0 + 0x348); Bearing_turn_quadrant(p, (u8 *)t + 0x3E, 0, 0); }", 1),
    # the fixed forms: no hit
    ("fixed: real arrays passed to the indexed callee",
     "void f(void) { s32 fix[4]; s16 pos[4]; Math_round_fixed_to_s16(fix, pos); }", 0),
    ("array guard: even a tagged whole-struct cast is not an array",
     "void f(Mv *m) { Math_round_fixed_to_s16((s32 *)&m->fix, (s16 *)&m->pos); /* PS1-layout */ }", 1, "[3e]"),
    ("fixed: a view that covers the touched bytes",
     "void f(Rec *arg0) { Sub *s0 = (Sub *)((u8 *)arg0 + 0x348); *(s16 *)((u8 *)s0 + 0x3E) = 0; }", 0),
    ("fixed: the sixth argument formed from the enclosing record",
     "void f(Rec *arg0) { Nearobj_append_single((u8 *)arg0, 0x50, 0, 0, 0, (u8 *)arg0 + 0x4E0 /* PS1-layout */, 0, 0, 0); }", 0),
    # r8 (m7-headers7): check 2 reads `&&` and the binary `&` as an address-of (st17 func_80107C38 and func_80108040: `D_800C4C51 == 3 && D_800C4C58 == 0xA`)
    ("r8 negative: `x == 3 && D_800C4C58 == 0xA` is a logical and, not the address",
     "extern s32 D_800C4C58;\nextern u8 D_800C4C51;\nvoid f(Rec *arg0) { if (D_800C4C51 == 3 && D_800C4C58 == 0xA) { arg0->f00 = 1; } }", 0, CHECK2),
    ("r8 negative: `x == 3 && D_800C4C58 == 0x73` in a nested block (func_80108040)",
     "extern s32 D_800C4C58;\nextern u8 D_800C4C51;\nvoid f(Rec *arg0) { switch (arg0->f08) { case 1: if (D_800C4C51 == 3 && D_800C4C58 == 0x73) { arg0->f00 = 2; } break; } }", 0, CHECK2),
    ("r8 negative: `m & D_800C4C58` is a bitwise and with the value",
     "extern s32 D_800C4C58;\nvoid f(Rec *arg0) { s32 v = arg0->f10 & D_800C4C58; arg0->f10 = v; }", 0, CHECK2),
    ("r8 positive: `&D_800C4C58` as a call argument still hits",
     "extern s32 D_800C4C58;\nvoid f(Rec *arg0) { g(&D_800C4C58); }", 1, CHECK2),
    ("r8 positive: `return &D_800C4C58;` still hits",
     "extern s32 D_800C4C58;\ns32 *f(Rec *arg0) { return &D_800C4C58; }", 1, CHECK2),
    ("r8 positive: `(s32)(&D_800C4C58) + 1` still hits",
     "extern s32 D_800C4C58;\nvoid f(Rec *arg0) { arg0->f10 = (s32)(&D_800C4C58) + 1; }", 1, CHECK2),
    ("r8 positive: `(u32)&D_800C4C58` (a cast before the address-of) still hits",
     "extern s32 D_800C4C58;\nvoid f(Rec *arg0) { arg0->f14 = (u32)&D_800C4C58; }", 1, CHECK2),
    ("r8 positive: `(u8 *)&D_800C4C58` still hits",
     "extern s32 D_800C4C58;\nvoid f(Rec *arg0) { g((u8 *)&D_800C4C58); }", 1, CHECK2),
    ("r8 positive: `x = c && 1; g(&D_800C4C58)` the && elsewhere does not hide the address",
     "extern s32 D_800C4C58;\nvoid f(Rec *arg0) { s32 x = arg0->f10 && D_800C4C58; g(&D_800C4C58); }", 1, CHECK2),
    # r8 r2 (m7-headers7 review finding 4): recall for qualified casts and `x && &D` (a unary & after the operator token `&&`)
    ("r8 positive: `(const u32)&D_800C4C58` (a qualified cast type) still hits",
     "extern s32 D_800C4C58;\nvoid f(Rec *arg0) { g((const u32)&D_800C4C58); }", 1, CHECK2),
    ("r8 positive: `(volatile u32)&D_800C4C58` (a qualified cast type) still hits",
     "extern s32 D_800C4C58;\nvoid f(Rec *arg0) { g((volatile u32)&D_800C4C58); }", 1, CHECK2),
    ("r8 positive: `(const u8 *)&D_800C4C58` still hits",
     "extern s32 D_800C4C58;\nvoid f(Rec *arg0) { g((const u8 *)&D_800C4C58); }", 1, CHECK2),
    ("r8 positive: `x && &D_800C4C58` (unary & after the && operator) still hits",
     "extern s32 D_800C4C58;\nvoid f(Rec *arg0) { g(arg0->f10 && &D_800C4C58); }", 1, CHECK2),
    ("r8 positive: `x || &D_800C4C58` still hits",
     "extern s32 D_800C4C58;\nvoid f(Rec *arg0) { g(arg0->f10 || &D_800C4C58); }", 1, CHECK2),
    ("r8 negative: `x &&D_800C4C58` (no space) is a logical and",
     "extern s32 D_800C4C58;\nvoid f(Rec *arg0) { if (arg0->f10 &&D_800C4C58) { arg0->f00 = 1; } }", 0, CHECK2),
    ("r8 negative: `(x) & D_800C4C58` is a bitwise and",
     "extern s32 D_800C4C58;\nvoid f(Rec *arg0) { arg0->f10 = (arg0->f14) & D_800C4C58; }", 0, CHECK2),
    # r3 (m7-headers17 review): a byte cast over a cast (or a parenthesised cast) of the record is still a byte view of it; the r2 patterns took one optional parenthesis
    ("r3 positive: `*(u32 *)((u8 *)((Rec *)h) + 0x44) = 0;` (nested cast inside the byte cast, st1a quad_actors_shutters.c)",
     "void f(Rec *h) { *(u32 *)((u8 *)((Rec *)h) + 0x44) = 0; }", 1, "offsets a byte view of a record"),
    ("r3 positive: the same on `arg0` inside `PS1_P(Rec, ...)->f03` (st1a quad_actors_shutters.c:430)",
     "void f(Rec *arg0) { if (PS1_P(Rec, *(u32 *)((u8 *)((Rec *)arg0) + 0x44))->f03 == 4) { arg0->f1C = 1; } }", 1, "offsets a byte view of a record"),
    ("r3 positive: `*(u32 *)((u8 *)((Rec *)h) + 0x360) = g(((Rec *)h)->f1C);` (st06 charge_and_path_actors.c:179)",
     "void f(Rec *h) { *(u32 *)((u8 *)((Rec *)h) + 0x360) = g(((Rec *)h)->f1C); }", 1, "offsets a byte view of a record"),
    ("r3 positive: `u8 *p = (u8 *)(Rec *)h + 0x500;` (a cast without parentheses inside the byte cast)",
     "void f(Rec *h) { u8 *p = (u8 *)(Rec *)h + 0x500; p[0] = 1; }", 1, "offsets a byte view of a record"),
    ("r3 positive: `((u8 *)((Rec *)h))[6]` (the indexed spelling with an inner cast)",
     "void f(Rec *h) { ((u8 *)((Rec *)h))[6] = 0; }", 1, "offsets a byte view of a record"),
    ("r3 positive: `(u8 *)(((Rec *)(h))) + 4` (redundant parentheses around the inner cast)",
     "void f(Rec *h) { g((u8 *)(((Rec *)(h))) + 4); }", 1, "offsets a byte view of a record"),
    ("r3 positive: `(u8 *)((const Rec *)h->sub) + 4` (a qualified inner cast over a member chain)",
     "void f(Rec *h) { g((u8 *)((const Rec *)h->sub) + 4); }", 1, "offsets a byte view of a record"),
    ("r3 positive: `*(u16 *)((u8 *)PS1_P(u8, D_8012BB20[i]) + 0x26) = 1;` (st06 flyers_and_routes.c:1084, a PS1_P view as the operand)",
     "void f(Rec *h) { *(u16 *)((u8 *)PS1_P(u8, D_8012BB20[0]) + 0x26) = 1; }", 1, "offsets a byte view of a record"),
    ("r3 negative: the nested-cast forms with the tag stay quiet",
     "void f(Rec *h) { *(u32 *)((u8 *)((Rec *)h) + 0x44) = 0; /* PS1-layout */\n u8 *p = (u8 *)(Rec *)h + 0x500; /* PS1-layout */\n p[0] = 1; }", 0, "offsets a byte view of a record"),
    ("r3 negative: `(u8 *)((Rec *)h)` with no offset is not a view",
     "void f(Rec *h) { g((u8 *)((Rec *)h)); }", 0, "offsets a byte view of a record"),
    ("r3 negative: a loaded value plus a constant, `*(u8 *)((Rec *)h) + 8`, is not a pointer view",
     "void f(Rec *h) { s32 v = *(u8 *)((Rec *)h) + 8; h->f1C = v; }", 0, "offsets a byte view of a record"),
]


def selftest():
    bad = 0
    for case in SELFTEST_CASES:
        name, text, want = case[:3]
        tag = case[3] if len(case) > 3 else "[3d]"
        hits = [h for h in lint("", SELFTEST_PRELUDE + "\n" + text + "\n") if tag in h]
        ok = (len(hits) == 0) if want == 0 else (len(hits) >= want)
        print(("ok   " if ok else "FAIL ") + name + (f" ({len(hits)} hit(s))" if hits or not ok else ""))
        if not ok:
            bad += 1
            for h in hits:
                print("       " + h)
    print(f"extentlint --selftest: {len(SELFTEST_CASES) - bad}/{len(SELFTEST_CASES)} ok", file=sys.stderr)
    return 1 if bad else 0


def git_out(*args, check=True):
    import subprocess
    r = subprocess.run(["git", *args], capture_output=True, text=True)
    if check and r.returncode:
        raise RuntimeError(f"git {' '.join(args)}: {r.stderr.strip() or 'exit ' + str(r.returncode)}")
    return r


def hit_function(text, hit):
    """The function of `text` a hit belongs to: `line N: ...` the definition holding line N, `NAME: ...` a function the text defines;
    else None (a file-level hit: a declaration of a name the file does not define)."""
    import lint_accepted
    m = re.match(r"line (\d+): ", hit)
    if m:
        return lint_accepted.enclosing(text, int(m.group(1)))
    m = re.match(r"([A-Za-z_]\w*): ", hit)
    if m and any(name == m.group(1) for _, _, name in lint_accepted.spans(text)):
        return m.group(1)
    return None


def src_headers(listing):
    """The headers in a `git ls-tree -r --name-only REV -- src`: a byte buffer mark's types are looked up there too, so whoever unpacks the
    include/ of a revision for `ROOT_OVERRIDE` unpacks these with it. A name git had to quote is an error: its types would be missing."""
    names = listing.split("\n")
    quoted = [p for p in names if p.startswith('"')]
    if quoted:
        raise RuntimeError(f"a path under src/ this check cannot read: {quoted[0]}")
    return [p for p in names if p.endswith(".h")]


def lint_range(args, only=None, baseline_dir=None, include_root=None):
    """`--range A B`: the functions B's .c files under src/ changed against A; exit 0 clean, 1 hits, 2 error.
    `only` limits the files, `baseline_dir` holds the census to read instead of the working tree's,
    `include_root` an unpacked include/ of B with the headers of src/ (tools/stagedlint.py)."""
    global ROOT_OVERRIDE
    import shutil, subprocess, tempfile
    if len(args) != 2:
        print("usage: extentlint.py --range A B", file=sys.stderr)
        return 2
    a, b = args
    tmp, baseline = None if include_root else tempfile.mkdtemp(prefix="extentlint-"), None
    try:
        try:
            for c in (a, b):
                git_out("rev-parse", "--verify", "--quiet", c + "^{commit}")
            import xdeclcheck
            steps, origins = xdeclcheck.rename_steps(a, b)
            from rangebase import comparison_base
            range_base, a = a, comparison_base(".", a, b)
            names = git_out("diff", "--no-renames", "--name-only", "--diff-filter=AM", a, b, "--", "src").stdout.split()
            if tmp:
                tar = subprocess.run(["git", "archive", b, "include", *src_headers(git_out("ls-tree", "-r", "--name-only", b, "--", "src").stdout)],
                                     capture_output=True)
                if tar.returncode:
                    raise RuntimeError("git archive " + b + " include: " + tar.stderr.decode(errors="replace").strip())
                subprocess.run(["tar", "-x", "-C", tmp], input=tar.stdout, check=True)
        except (RuntimeError, subprocess.CalledProcessError, OSError) as e:
            print(f"extentlint --range: {e}", file=sys.stderr)
            return 2
        ROOT_OVERRIDE = tmp or include_root
        import filecut, lint_accepted
        total, baseline = 0, lint_accepted.Baseline(directory=baseline_dir or lint_accepted.BASELINE_DIR)
        try:
            # m7-lintrename1: a hit the comparison base already had on the same body, or on one the range only renamed (the
            # shared rename proof), is inherited: lint_accepted.RangeBase
            # The comparison base may be a tree (rangebase.comparison_base: integration replayed onto BASE); the walk needs a commit,
            # so the range's own base commit is the RangeBase: a finding is carried only through proved steps from that commit.
            baseline.range_base = lint_accepted.RangeBase(".", range_base)
        except lint_accepted.LoadError as e:
            print(f"extentlint --range: {e}", file=sys.stderr)
            return 2
        cuts = filecut.cut_texts(lambda *c: git_out(*c).stdout, a, b)       # a file cut out of another: its moved functions are not new
        head_sha = git_out("rev-parse", "--verify", b + "^{commit}").stdout.strip()
        for p in names:
            if not p.endswith(".c") or only is not None and p not in only:
                continue
            new = git_out("show", f"{b}:{p}", check=False)
            if new.returncode:
                continue
            old = git_out("show", f"{a}:{p}", check=False)
            decl_old = git_out("show", f"{a}:{origins.get(p, p)}", check=False)
            inherited_names = xdeclcheck.inherited_declaration_names(
                decl_old.stdout if decl_old.returncode == 0 else "", new.stdout, steps.get(p, []))
            overlay = not (p.startswith("src/") and not p.startswith("src/ovl/"))
            for h in lint(old.stdout if old.returncode == 0 else cuts.get(p, (None, ""))[1], new.stdout, overlay=overlay, path=p):
                if xdeclcheck.declaration_hit_name(h) in inherited_names:
                    print(f"inherited: LINT {p}: {h}")
                    continue
                # the baseline (config/lint_baseline/, user 2026-11-26 "Baseline them"): a hit of master's census on a function whose
                # body is unchanged or a proven rename (tools/lint_accepted.py) is printed and not counted
                func = hit_function(new.stdout, h)
                try:
                    bid = func and baseline.match("extentlint", "LINT", p, func, h, new.stdout, head_sha)
                except lint_accepted.LoadError as e:
                    print(f"extentlint --range: {e}", file=sys.stderr)
                    return 2
                if bid:
                    print(f"BASELINE ({bid}): LINT {p}: {h}")
                    continue
                print(f"LINT {p}: {h}")
                total += 1
        print(f"extentlint --range: {total} hit(s){lint_accepted.skipped_note(baseline.skipped)}"
              f"{lint_accepted.inherited_note(baseline)}", file=sys.stderr)
        return 1 if total else 0
    finally:
        ROOT_OVERRIDE = None
        if baseline is not None and baseline.range_base is not None:
            baseline.range_base.close()
        if tmp:
            shutil.rmtree(tmp, ignore_errors=True)


def main(argv):
    if argv and argv[0] == "--selftest":
        return selftest()
    if argv and argv[0] == "--tree":
        total = 0
        for d in argv[1:]:
            for dp, _, fns in sorted(os.walk(d)):
                for fn in sorted(fns):
                    if not fn.endswith(".c"):
                        continue
                    p = os.path.join(dp, fn)
                    for h in lint("", open(p, errors="replace").read(), path=p):
                        print(f"LINT {p}: {h}")
                        total += 1
        print(f"extentlint --tree: {total} hit(s)", file=sys.stderr)
        return 1 if total else 0
    if argv and argv[0] == "--range":
        return lint_range(argv[1:])
    if len(argv) < 2 or argv[0].startswith("--"):
        print(__doc__.split("\n\n")[0], file=sys.stderr)
        return 2
    orig_p, new_p, funcs = argv[0], argv[1], set(argv[2:])
    hits = lint(open(orig_p).read(), open(new_p).read(), funcs, overlay=not ("/src/" in new_p and "/src/ovl/" not in new_p), path=new_p)
    for h in hits:
        print("LINT " + h)
    return 1 if hits else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
