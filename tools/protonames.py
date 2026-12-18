#!/usr/bin/env python3
"""Prototype parameter names: replace m2c's default `argN` parameter names in prototypes with the names of the function's own
C definition (m7-protonames1; the census proposal `docs/naming.md`, "The naming pass"; m7-namecensus2 §8).

    tools/protonames.py [--dry-run] [--unit U ...] [--root DIR]     (default: --dry-run; prints per-file counts and every finding)
    tools/protonames.py --write [--unit U ...]                      (writes the files, no commit)
    tools/protonames.py --commit [--unit U ...]                     (writes and commits, one commit per unit)

Scope: every `.c` / `.h` file git knows under `src/` and `include/`. A prototype is a declaration `SPEC... NAME(PARAMS);` at file scope or at
block scope (inside a function body, e.g. `void func_800322A8(u8 *rec, s32 arg1, s32 arg2);`) with at least one parameter named
`argN` (`arg0`, `arg8`, `argC`: m2c's form, digits and upper-case hex; `argc` is not one). Comments and string literals are skipped (the
lexer of `tools/rename.py`, `strip_c`).

For each such prototype, in this order (never an invented name):
1. Its C definition: a body of that name in the prototype's unit (a file of `src/main`, `src/logo`, `src/ovl/<id>`, `src/pc` or its own
   header `include/ovl/<id>*.h` / `include/<id>*.h`); an overlay, its header and the PC files also see main's definitions; a PC file's
   `st05__NAME` is st05's `NAME`; a shared header (`include/`) sees main and `src/pc`, then any overlay whose definitions all agree.
   A definition in a `VERSION_PC` arm counts only when there is no other. The candidates whose return and parameter types equal the
   prototype's (`s32`/`sint32`/`int` and the other aliases of `include/common.h` are one type) are kept; a two-arm pair (FUNCTIONAL /
   PS1-exact) gives one candidate per arm. Several kept candidates must give the same names, else the prototype is REFUSED (ambiguous).
   No candidate with equal types: MISMATCH (reported, skipped: it may be a real stale prototype). A definition parameter that is itself
   `argN` leaves that `argN` as it is.
2. No C definition: the function's naming row (`docs/naming/*.md`, a table row whose Name cell names it and whose text says
   ``parameter `a` `` / ``parameters `a`, `b` and `c` ``, in the row's unit) when it lists exactly as many names as the prototype has
   parameters.
3. Else the `argN` names are dropped (`void f(s32 arg0, u8 *arg1);` -> `void f(s32, u8 *);`).

Each new name replaces the `argN` token in place, so the prototype keeps its line(s) (no reflow: file:line citations stay valid).
A new name is REFUSED (the whole prototype is left alone) when it is a macro defined anywhere in `src/` or `include/` (a superset of the
macros in scope), when it is a file-scope identifier (global, function, typedef, enumerator) the file can see (its own, any non-`static`
one of the tree, and in a test or check program of `src/pc/<dir>` its program's; nothing else sees a program's) that the file uses after
the prototype. Not a use: the function's own definitions, a member name (after `.` / `->`, or declared in a struct or union body), a parameter name of a file-scope declarator,
and inside a function body a name that body declares itself (a parameter, or a local `TYPE [*]name` declared anywhere in the body:
block scopes are not told apart, so a global used in a body before a same-named inner local is missed). Also refused when a
block-scope prototype's enclosing function uses it, or when it would repeat another parameter's name.
SKIPPED, never edited: a prototype inside a `#define` and one in a `VERSION_PC` arm (`#ifdef VERSION_PC`, the `#else` of `#ifndef
VERSION_PC`, both arms of any other condition naming VERSION_PC) or in a `PC_HOOK(...)` argument: hook text tools grep by text.
A typedef of a function type and a function-pointer declarator are not prototypes (counted as skipped).
A conditional (`#if`/`#else`) whose arms leave different brace or parenthesis depths, or the same non-zero one
(`#ifdef X f(a) { #else f(void) { #endif`), is read through its first arm only; a later arm holding an `argN` is counted as skipped.

Fail closed (each is a GAP line and exit 1; `--write` / `--commit` then write nothing): a file that cannot be read as UTF-8, a file whose
braces or `#if`/`#endif` do not balance, a declaration-like statement with an `argN` parameter the parser cannot read, a naming-row
directory that cannot be read, a `git ls-files` failure. `--commit` also refuses a file with uncommitted changes; a unit whose commit
fails (a hook) has its files restored from HEAD and stops the run (exit 1). Exit 0 clean, 1 GAP or failed commit, 2 usage.
"""
import argparse
import os
import re
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from rename import strip_c  # noqa: E402  (the lexer of tools/rename.py: comments and strings blanked, newlines kept)

ROOT = Path(__file__).resolve().parents[1]

ARG = re.compile(r"arg[0-9A-F]+")
OVERLAY = re.compile(r"st[0-9a-f]{2}|shl_[0-9a-f]{2}|support")
TOKEN = re.compile(r"[A-Za-z_]\w*|\d\w*|\.\.\.|->|\S")
IDENT = re.compile(r"[A-Za-z_]\w*")
DIRECTIVE = re.compile(r"[ \t]*#[ \t]*(\w*)(.*)")
DEFINE = re.compile(r"[ \t]*#[ \t]*define[ \t]+([A-Za-z_]\w*)")

STMT_KEYWORDS = frozenset("return if else while for do switch case default goto break continue sizeof".split())
BUILTIN = frozenset("void char short int long float double signed unsigned _Bool".split())
QUALIFIERS = frozenset("const volatile register restrict __restrict __restrict__".split())
STORAGE = frozenset("extern static inline __inline __inline__ auto".split())
TAGS = frozenset("struct union enum".split())
C_KEYWORDS = STMT_KEYWORDS | BUILTIN | QUALIFIERS | STORAGE | TAGS | {"typedef", "__attribute__", "__asm__", "asm"}
ALIAS = {"sint8": "s8", "uint8": "u8", "sint16": "s16", "uint16": "u16", "sint32": "s32", "uint32": "u32"}
# multi-word built-in spellings of the aliases (include/common.h: s32 = signed int, u32 = unsigned int, ...)
BUILTIN_SEQ = [(("unsigned", "int"), "u32"), (("signed", "int"), "s32"), (("unsigned", "short"), "u16"), (("signed", "short"), "s16"),
               (("unsigned", "char"), "u8"), (("signed", "char"), "s8"), (("int",), "s32"), (("unsigned",), "u32"), (("short",), "s16")]
PREFIX = {"main": "main", "include": "main", "pc": "main", "logo": "logo", "support": "sup"}


class Gap(Exception):
    pass


# ---------------------------------------------------------------------------------------------------- units

def unit_of(rel, overlays):
    """The unit a file belongs to: main, logo, pc, an overlay id, or `include` (a shared header)."""
    parts = rel.split("/")
    if rel.startswith("src/main/"):
        return "main"
    if rel.startswith("src/logo/"):
        return "logo"
    if rel.startswith("src/pc/"):
        return "pc"
    if rel.startswith("src/ovl/") and len(parts) > 3:
        return parts[2]
    if rel.startswith("include/"):
        base = parts[-1]
        for ov in overlays:
            if base.startswith(ov) and (len(parts) == 3 and parts[1] == "ovl" or len(parts) == 2 and re.fullmatch(re.escape(ov) + r"(_\w+)?\.h", base)):
                return ov
        return "include"
    return "include"


def search_units(unit):
    """Where a prototype of `unit` looks for its definition, in order (`*` = every overlay, used when all agree)."""
    if unit in ("main", "logo"):
        return [unit]
    if unit == "pc":
        return ["main", "pc"]
    if unit == "include":
        return ["main", "pc", "*"]
    return [unit, "main"]


# ---------------------------------------------------------------------------------------------------- one file

class Param:
    def __init__(self, toks, name_idx):
        self.toks = toks            # [(text, offset)]
        self.name_idx = name_idx    # index into toks of the name, or None
        self.name = toks[name_idx][0] if name_idx is not None else None
        self.offset = toks[name_idx][1] if name_idx is not None else None
        self.type = norm_type([t for i, (t, _) in enumerate(toks) if i != name_idx])


class Decl:
    """A prototype or a definition."""

    def __init__(self, rel, unit, name, ret, params, start, end, line):
        self.rel, self.unit, self.name, self.ret, self.params = rel, unit, name, ret, params
        self.start, self.end, self.line = start, end, line
        self.pc = False             # in a VERSION_PC arm
        self.block = None           # block-scope prototype: (start, end) offsets of the enclosing function
        self.end_line = line

    @property
    def types(self):
        return (self.ret, tuple(p.type for p in self.params))

    def where(self):
        return f"{self.rel}:{self.line}"


def norm_type(words):
    """A type's words as one comparable string: qualifier order kept, aliases folded, `*` tight."""
    words = [w for w in words if w not in ("register",)]
    out, i = [], 0
    while i < len(words):
        for seq, rep in BUILTIN_SEQ:
            if tuple(words[i:i + len(seq)]) == seq:
                out.append(rep)
                i += len(seq)
                break
        else:
            out.append(ALIAS.get(words[i], words[i]))
            i += 1
    s = " ".join(out)
    s = re.sub(r"\s*\*\s*", "*", s)
    s = re.sub(r"\s*([()\[\],])\s*", r"\1", s)
    return s


def split_top(toks, sep=","):
    out, cur, depth = [], [], 0
    for t in toks:
        if t[0] in "([":
            depth += 1
        elif t[0] in ")]":
            depth -= 1
        if t[0] == sep and depth == 0:
            out.append(cur)
            cur = []
        else:
            cur.append(t)
    out.append(cur)
    return out


def match_close(toks, i):
    depth = 0
    for j in range(i, len(toks)):
        if toks[j][0] in "([":
            depth += 1
        elif toks[j][0] in ")]":
            depth -= 1
            if depth == 0:
                return j
    return None


def parse_param(toks):
    """A Param, or None when the parameter cannot be read."""
    texts = [t for t, _ in toks]
    if not toks:
        return None
    if texts == ["..."]:
        return Param(toks, None)
    # a function-pointer parameter: `RET (*NAME)(ARGS)`
    for i in range(len(texts) - 2):
        if texts[i] == "(" and texts[i + 1] == "*":
            j = i + 2
            while j < len(texts) and texts[j] in QUALIFIERS:
                j += 1
            if j < len(texts) and IDENT.fullmatch(texts[j]) and j + 1 < len(texts) and texts[j + 1] == ")":
                return Param(toks, j)
            if j < len(texts) and texts[j] == ")":
                return Param(toks, None)
            return None
    if "(" in texts:
        return None
    end = texts.index("[") if "[" in texts else len(texts)
    words = texts[:end]
    if any(not (IDENT.fullmatch(w) or w == "*") for w in words):
        return None
    idents = [(i, w) for i, w in enumerate(words) if IDENT.fullmatch(w) and w not in QUALIFIERS]
    if not idents:
        return None
    last_i, last = idents[-1]
    tagged = last_i > 0 and words[last_i - 1] in TAGS
    others = [w for i, w in idents[:-1] if w not in TAGS]
    if last in BUILTIN or tagged or not others:
        return Param(toks, None)
    return Param(toks, last_i)


def parse_decl(toks):
    """Read `SPEC... NAME(PARAMS) [__attribute__((...))]` from a statement's tokens.
    Returns (kind, value): ('decl', (name, ret, params, name_tok)), ('typedef'|'fnptr'|'other', None) or ('unparsed', why)."""
    texts = [t for t, _ in toks]
    depth, p = 0, None
    for i, t in enumerate(texts):
        if t == "=" and depth == 0:
            return "other", None
        if t == "(":
            if depth == 0 and p is None:
                p = i
            depth += 1
        elif t == ")":
            depth -= 1
    if p is None:
        return "other", None
    prefix = texts[:p]
    if not prefix:
        return "other", None
    if any(w in STMT_KEYWORDS for w in prefix):
        return "other", None
    if "typedef" in texts:
        return "typedef", None
    if not IDENT.fullmatch(prefix[-1]) or prefix[-1] in C_KEYWORDS:
        return ("fnptr", None) if p + 1 < len(texts) and texts[p + 1] == "*" else ("other", None)
    spec = prefix[:-1]
    if not spec or any(not (IDENT.fullmatch(w) or w == "*") for w in spec):
        return "other", None
    q = match_close(toks, p)
    if q is None:
        return "unparsed", "unbalanced parentheses"
    rest = texts[q + 1:]
    if rest:
        if rest[0] in ("__attribute__", "__asm__", "asm") and len(rest) > 1 and rest[1] == "(" and match_close(toks[q + 1:], 1) == len(rest) - 1:
            pass
        else:
            return "unparsed", "tokens after the parameter list (several declarators?)"
    inner = toks[p + 1:q]
    params = []
    if [t for t, _ in inner] not in ([], ["void"]):
        for part in split_top(inner):
            par = parse_param(part)
            if par is None:
                return "unparsed", "a parameter the parser cannot read: `" + " ".join(t for t, _ in part) + "`"
            params.append(par)
    ret = norm_type([w for w in spec if w not in STORAGE and w != "__attribute__"])
    return "decl", (prefix[-1], ret, params, toks[p - 1])


def definition_tail(toks):
    """The tokens of a definition's head without anything a macro left before it (`INCLUDE_RODATA(...)` with no `;`): the last
    parenthesised group, its name and the run of specifier words before the name."""
    texts = [t for t, _ in toks]
    depth = 0
    for p in range(len(texts) - 1, -1, -1):
        if texts[p] == ")":
            depth += 1
        elif texts[p] == "(":
            depth -= 1
            if depth == 0:
                break
    else:
        return toks
    k = p - 1
    while k > 0 and (IDENT.fullmatch(texts[k - 1]) or texts[k - 1] == "*"):
        k -= 1
    return toks[k:] if k >= 0 else toks


class FileScan:
    def __init__(self, rel, text, unit):
        self.rel, self.text, self.unit = rel, text, unit
        self.protos, self.defs, self.gaps = [], [], []
        self.skipped = []           # (line, name or '', why)
        self.macros = set()
        self.globals = set()
        self.statics = set()        # file-scope identifiers declared `static`: seen by this file only
        self.idents_at = []         # (offset, ident) of every identifier token, for "used after"
        self.code = None
        self.pc_ranges = []
        self.struct_ranges = []     # (open, close) offsets of every struct/union body: its declarator names are members

    def line_of(self, off):
        return self.text.count("\n", 0, off) + 1

    def preprocess(self):
        """Blank comments, strings and directives; record the macros, the #define bodies and the VERSION_PC arms."""
        code = list(strip_c(self.text))
        lines = "".join(code).split("\n")
        off, i = 0, 0
        stack = []                  # per #if: [pc_this_arm, kind] kind: 'pos' (#ifdef VERSION_PC), 'neg', 'any', None
        starts = []
        pc_start = None
        groups, done = [], []       # per #if: the arms' (start, end) offsets; done: closed groups, innermost first
        while i < len(lines):
            ln = lines[i]
            m = DIRECTIVE.match(ln)
            span_start = off
            if m and ln.lstrip().startswith("#"):
                # the directive and its continuation lines
                j = i
                full = ln
                while lines[j].rstrip().endswith("\\") and j + 1 < len(lines):
                    j += 1
                    full += "\n" + lines[j]
                span_end = off + len(full)
                word, rest = m.group(1), m.group(2)
                was_pc = any(s[0] for s in stack)
                if word == "define":
                    d = DEFINE.match(ln)
                    if d:
                        self.macros.add(d.group(1))
                    if ARG.search(full) and re.search(r"\(\s*[^()]*\b" + ARG.pattern + r"\b", full):
                        self.skipped.append((i + 1, "", "macro definition"))
                elif word in ("if", "ifdef", "ifndef"):
                    mentions = "VERSION_PC" in rest
                    if not mentions:
                        stack.append([False, None])
                    elif word == "ifdef" or (word == "if" and re.fullmatch(
                            r"\s*(defined\s*\(?\s*VERSION_PC\s*\)?|VERSION_PC)\s*", rest)):
                        stack.append([True, "pos"])
                    elif word == "ifndef" or re.fullmatch(r"\s*!\s*defined\s*\(?\s*VERSION_PC\s*\)?\s*", rest):
                        stack.append([False, "neg"])
                    else:
                        stack.append([True, "any"])
                    groups.append([[], span_end + 1, i + 1])
                elif word == "elif":
                    if not stack:
                        raise Gap(f"{self.rel}:{i + 1}: #elif without #if")
                    if stack[-1][1] is not None or "VERSION_PC" in rest:
                        stack[-1] = [True, "any"]
                    groups[-1][0].append((groups[-1][1], span_start, None))
                    groups[-1][1] = span_end + 1
                elif word == "else":
                    if not stack:
                        raise Gap(f"{self.rel}:{i + 1}: #else without #if")
                    k = stack[-1][1]
                    stack[-1][0] = {"pos": False, "neg": True, "any": True}.get(k, False)
                    groups[-1][0].append((groups[-1][1], span_start, None))
                    groups[-1][1] = span_end + 1
                elif word == "endif":
                    if not stack:
                        raise Gap(f"{self.rel}:{i + 1}: #endif without #if")
                    stack.pop()
                    g = groups.pop()
                    g[0].append((g[1], span_start, None))
                    done.append((g[0], g[2]))
                now_pc = any(s[0] for s in stack)
                if now_pc and not was_pc:
                    pc_start = span_end
                elif was_pc and not now_pc:
                    self.pc_ranges.append((pc_start, span_start))
                    pc_start = None
                for k in range(span_start, span_end):
                    if code[k] != "\n":
                        code[k] = " "
                off = span_end + 1
                i = j + 1
                continue
            off += len(ln) + 1
            i += 1
        if stack:
            raise Gap(f"{self.rel}: #if without #endif")
        # `#if A  f(...) {  #else  g(...) {  #endif`: both arms are read, so their braces would count twice. When the arms of a
        # group leave different brace or parenthesis depths, or the same non-zero one (each arm opens its own body), only the
        # first arm is read; a later arm is blanked (counted as skipped when it holds an argN). Inner groups are settled first
        # (`done` is in #endif order).
        for arms, gline in done:
            def delta(a, b):
                seg = code[a:b]
                return (seg.count("{") - seg.count("}"), seg.count("(") - seg.count(")"))
            deltas = {delta(a, b) for a, b, _ in arms}
            if len(arms) > 1 and (len(deltas) > 1 or deltas != {(0, 0)}):
                for a, b, _ in arms[1:]:
                    seg = "".join(code[a:b])
                    if ARG.search(seg):
                        self.skipped.append((self.line_of(a), "", "a conditional arm whose braces differ from the first arm's"))
                    for k in range(a, b):
                        if code[k] != "\n":
                            code[k] = " "
        code = "".join(code)
        # PC_HOOK(...) arguments: hook text
        for m in re.finditer(r"\bPC_HOOK\s*\(", code):
            depth, k = 0, m.end() - 1
            while k < len(code):
                if code[k] == "(":
                    depth += 1
                elif code[k] == ")":
                    depth -= 1
                    if depth == 0:
                        break
                k += 1
            self.pc_ranges.append((m.start(), k + 1))
        self.code = code

    def in_pc(self, off):
        return any(a <= off < b for a, b in self.pc_ranges)

    def scan(self):
        self.preprocess()
        toks = [(m.group(0), m.start()) for m in TOKEN.finditer(self.code)]
        self.idents_at = [(o, t) for t, o in toks if IDENT.fullmatch(t)]
        stack = []                  # context per open brace: ['func', start_off] / ['struct'] / ['enum'] / ['init'] / ['block']
        start, paren = 0, 0
        for i, (t, off) in enumerate(toks):
            if t in "([":
                paren += 1
                continue
            if t in ")]":
                paren -= 1
                if paren < 0:
                    raise Gap(f"{self.rel}:{self.line_of(off)}: unbalanced `)`")
                continue
            if paren:
                continue
            if t == ";":
                self.statement(toks[start:i], stack, off)
                start = i + 1
            elif t == "{":
                stack.append(self.open_brace(toks[start:i], stack, off))
                start = i + 1
            elif t == "}":
                if not stack:
                    raise Gap(f"{self.rel}:{self.line_of(off)}: unbalanced `}}`")
                ctx = stack.pop()
                if ctx[0] == "struct":
                    self.struct_ranges.append((ctx[1], off))
                if ctx[0] == "enum":
                    self.enumerator(toks[start:i])
                if ctx[0] == "func":
                    for d in self.defs:
                        if d.end == ctx[1]:
                            d.body_end = off
                    for d in self.protos:
                        if d.block == ("open", ctx[1]):
                            d.block = (ctx[1], off)
                start = i + 1
            elif t == "," and stack and stack[-1][0] == "enum":
                self.enumerator(toks[start:i])
                start = i + 1
        if stack or paren:
            raise Gap(f"{self.rel}: unbalanced braces or parentheses at the end of the file")
        self.mark_non_uses(toks)

    def mark_non_uses(self, toks):
        """Identifier occurrences that cannot refer to a file-scope identifier: a member name (after `.` / `->`), a parameter name
        of a declarator at file scope (prototype scope), and, inside a function body, a name that body declares itself (one of its
        parameters, or a local declared anywhere in it: block scopes are not told apart, see `refusal`)."""
        self.non_use = set()
        texts = [t for t, _ in toks]
        bodies = [(d.end, d.body_end, {q.name for q in d.params if q.name}) for d in self.defs if hasattr(d, "body_end")]
        bodies.sort(key=lambda x: x[0])
        in_body = [None] * len(toks)
        bi = 0
        for i, (_, o) in enumerate(toks):
            while bi < len(bodies) and bodies[bi][1] < o:
                bi += 1
            if bi < len(bodies) and bodies[bi][0] <= o:
                in_body[i] = bi
        locals_ = [set(names) for _, _, names in bodies]
        depth = 0
        for i, (t, o) in enumerate(toks):
            if t in "([":
                depth += 1
            elif t in ")]":
                depth -= 1
            if not IDENT.fullmatch(t) or t in C_KEYWORDS:
                continue
            prev = texts[i - 1] if i else ""
            nxt = texts[i + 1] if i + 1 < len(texts) else ""
            if prev in (".", "->"):
                self.non_use.add(o)
                continue
            # a member's name in a struct or union body (`u32 rec;`, `u8 *p, buf[4];`, `u32 f : 3;`)
            if (nxt in (";", ",", "[", ":") and (prev == "*" or (IDENT.fullmatch(prev) and prev not in STMT_KEYWORDS))
                    and any(a < o < b for a, b in self.struct_ranges)):
                self.non_use.add(o)
                continue
            bi = in_body[i]
            if bi is None:
                if depth > 0 and nxt in (",", ")", "[") and (prev == "*" or (IDENT.fullmatch(prev) and prev not in STMT_KEYWORDS)):
                    self.non_use.add(o)
                continue
            # a local declaration: from the statement start to here only type words and `*`, then `;` `=` `[` `,` `)`
            if nxt in (";", "=", "[", ",", ")") and i > 0:
                k = i - 1
                while k >= 0 and (texts[k] == "*" or (IDENT.fullmatch(texts[k]) and texts[k] not in STMT_KEYWORDS)):
                    k -= 1
                words = texts[k + 1:i]
                starts = k < 0 or texts[k] in (";", "{", "}") or (texts[k] == "(" and k > 0 and texts[k - 1] == "for")
                if starts and any(IDENT.fullmatch(w) for w in words):
                    locals_[bi].add(t)
        for i, (t, o) in enumerate(toks):
            bi = in_body[i]
            if bi is not None and t in locals_[bi]:
                self.non_use.add(o)

    def enumerator(self, toks):
        if toks and IDENT.fullmatch(toks[0][0]):
            self.globals.add(toks[0][0])

    def file_scope_idents(self, toks):
        depth = 0
        static = any(t == "static" for t, _ in toks)
        for t, _ in toks:
            if t in "([":
                depth += 1
            elif t in ")]":
                depth -= 1
            elif depth == 0 and IDENT.fullmatch(t) and t not in C_KEYWORDS:
                self.globals.add(t)
                if static:
                    self.statics.add(t)

    def open_brace(self, toks, stack, off):
        top = stack[-1][0] if stack else None
        texts = [t for t, _ in toks]
        if top in ("struct", "init", "enum"):
            return ["init"] if top != "struct" else (["struct", off] if any(w in TAGS for w in texts) else ["init"])
        if "=" in texts:
            if not stack:
                self.file_scope_idents(toks)
            return ["init"]
        if any(w in ("struct", "union") for w in texts) and (not texts or texts[-1] != ")"):
            return ["struct", off]
        if "enum" in texts and (not texts or texts[-1] != ")"):
            return ["enum"]
        if not stack and texts and texts[-1] == ")":
            kind, val = parse_decl(definition_tail(toks))
            if kind == "decl":
                name, ret, params, _ = val
                d = Decl(self.rel, self.unit, name, ret, params, toks[0][1], off, self.line_of(toks[0][1]))
                d.pc = self.in_pc(toks[0][1])
                self.defs.append(d)
                self.globals.add(name)
                if "static" in texts:
                    self.statics.add(name)
                return ["func", off]
            if not stack and any(ARG.fullmatch(t) for t in texts):
                self.gaps.append(f"{self.rel}:{self.line_of(toks[0][1])}: a function definition the parser cannot read")
            return ["block"]
        return ["block"]

    def statement(self, toks, stack, end_off):
        if not toks:
            return
        if not stack:
            self.file_scope_idents(toks)
        elif stack[-1][0] == "enum":
            self.enumerator(toks)
            return
        has_arg = any(ARG.fullmatch(t) for t, _ in toks)
        if not has_arg:
            return
        scope = None
        if stack:
            if stack[-1][0] not in ("func", "block") or not any(c[0] == "func" for c in stack):
                return
            scope = next(c for c in reversed(stack) if c[0] == "func")
        kind, val = parse_decl(toks)
        line = self.line_of(toks[0][1])
        if kind == "decl":
            name, ret, params, _ = val
            if not any(p.name and ARG.fullmatch(p.name) for p in params):
                return
            d = Decl(self.rel, self.unit, name, ret, params, toks[0][1], end_off, line)
            d.end_line = self.line_of(end_off)
            if scope is not None:
                d.block = ("open", scope[1])
            if self.in_pc(toks[0][1]):
                self.skipped.append((line, name, "VERSION_PC hook text"))
                return
            self.protos.append(d)
        elif kind in ("typedef", "fnptr"):
            self.skipped.append((line, "", "function typedef" if kind == "typedef" else "function-pointer declarator, not a prototype"))
        elif kind == "unparsed":
            if not self.in_pc(toks[0][1]):
                self.gaps.append(f"{self.rel}:{line}: unparsed declaration: {val}")
        elif scope is None:
            # a file-scope statement with argN that is no declaration the parser knows
            texts = [t for t, _ in toks]
            if "(" in texts and not self.in_pc(toks[0][1]) and not (IDENT.fullmatch(texts[0]) and texts[0].isupper()):
                self.gaps.append(f"{self.rel}:{line}: unparsed file-scope statement with an argN parameter")


# ---------------------------------------------------------------------------------------------------- the naming rows

ROW_UNIT = re.compile(r"`?(main|logo|st[0-9a-f]{2}|shl_[0-9a-f]{2}|support)\b")
ROW_PARAMS = re.compile(r"\b[Pp]arameters?\s+(`[A-Za-z_]\w*`(?:\s*(?:,\s*and|,|and)\s*`[A-Za-z_]\w*`)*)")


def naming_rows(root):
    """{(unit, function name): [parameter names] or None when two rows disagree}."""
    d = root / "docs" / "naming"
    files = sorted(d.glob("*.md")) if d.is_dir() else []
    single = root / "docs" / "naming.md"
    if not files and single.is_file():
        files = [single]
    if not files:
        raise Gap("docs/naming/: no naming rows to read")
    out = {}
    for f in files:
        try:
            text = f.read_text()
        except (OSError, UnicodeDecodeError) as e:
            raise Gap(f"{f.relative_to(root)}: cannot read the naming rows ({e})")
        for ln in text.splitlines():
            if not ln.startswith("|"):
                continue
            cells = [c.strip() for c in ln.strip().strip("|").split("|")]
            if len(cells) < 3:
                continue
            m = re.search(r"`([A-Za-z_]\w*)`", cells[1])
            pm = ROW_PARAMS.search(" | ".join(cells[2:]))
            if not m or not pm:
                continue
            names = re.findall(r"`([A-Za-z_]\w*)`", pm.group(1))
            units = {u for u in ROW_UNIT.findall(cells[0])} or {"main"}
            for u in units:
                key = (u, m.group(1))
                if key in out and out[key] != names:
                    out[key] = None
                else:
                    out[key] = names
    return out


# ---------------------------------------------------------------------------------------------------- the tree

def tree_files(root):
    r = subprocess.run(["git", "-C", str(root), "ls-files", "-z", "--cached", "--others", "--exclude-standard", "--", "src", "include"],
                       capture_output=True)
    if r.returncode != 0:
        raise Gap(f"git ls-files failed: {r.stderr.decode().strip()}")
    # Every listed path is kept, a tracked one missing from disk too: analyse() turns a path it cannot read into a GAP, so a
    # deleted (unstaged) definition file never silently drops its prototypes (m7-protonames1fix1).
    return sorted(p for p in set(r.stdout.decode().split("\0")) if p.endswith((".c", ".h")))


class Plan:
    def __init__(self):
        self.files = {}             # rel -> FileScan
        self.gaps = []
        self.edits = {}             # rel -> [(offset, old, new)]
        self.results = []           # (rel, line, name, outcome, detail)  outcome: copied/row/dropped/refused/mismatch/kept
        self.skipped = []           # (rel, line, name, why)


def analyse(root, units=None):
    root = Path(root)
    plan = Plan()
    overlays = sorted(p.name for p in (root / "src" / "ovl").iterdir() if p.is_dir() and OVERLAY.fullmatch(p.name)) \
        if (root / "src" / "ovl").is_dir() else []
    try:
        files = tree_files(root)
    except Gap as e:
        plan.gaps.append(str(e))
        return plan
    unread = []                     # tracked paths that could not be read: any prototype's definition may be in one
    for rel in files:
        path = root / rel
        if not path.is_file():
            what = "missing from the working tree" if not os.path.lexists(path) else "not a regular file"
            plan.gaps.append(f"{rel}: listed by git ls-files but {what}")
            unread.append(rel)
            continue
        try:
            text = path.read_bytes().decode()
        except (OSError, UnicodeDecodeError) as e:
            plan.gaps.append(f"{rel}: cannot read as UTF-8 text ({e.__class__.__name__})")
            unread.append(rel)
            continue
        fs = FileScan(rel, text, unit_of(rel, overlays))
        try:
            fs.scan()
        except Gap as e:
            plan.gaps.append(str(e))
            fs.protos = []
        plan.gaps += fs.gaps
        plan.files[rel] = fs
        plan.skipped += [(rel, ln, n, why) for ln, n, why in fs.skipped]
    if unread:
        # Fail closed (m7-protonames1fix1): with a tracked file unread the definition table is incomplete, so no
        # prototype is decided and no edit is planned; the GAP lines name the files.
        return plan
    try:
        rows = naming_rows(root)
    except Gap as e:
        plan.gaps.append(str(e))
        rows = {}
    defs = {}
    macros, globals_ = set(), set()
    program = {}                    # a test or check program of src/pc: its globals are its own
    for fs in plan.files.values():
        for d in fs.defs:
            defs.setdefault((d.unit, d.name), []).append(d)
        macros |= fs.macros
        own = test_program(fs.rel)
        if own:
            program.setdefault(own, set()).update(fs.globals - fs.statics)
        else:
            globals_ |= fs.globals - fs.statics
    for rel, fs in plan.files.items():
        if units and fs.unit not in units:
            continue
        seen = globals_ | program.get(test_program(rel), set())
        for p in fs.protos:
            decide(plan, fs, p, defs, rows, macros, seen, overlays)
    return plan


def test_program(rel):
    """`src/pc/<dir>` of a test or check program (its own executable: `functest`, `cardtest`, `xacheck`, ...), else None."""
    parts = rel.split("/")
    if len(parts) > 3 and parts[:2] == ["src", "pc"] and re.search(r"(test|check)$", parts[2]):
        return parts[2]
    return None


def candidates(p, defs, overlays):
    name, unit = p.name, p.unit
    looks = [(u, name) for u in search_units(unit)]
    m = re.fullmatch(r"(st[0-9a-f]{2}|shl_[0-9a-f]{2}|support|logo)__(\w+)", name)
    if unit == "pc" and m:
        looks = [(m.group(1), m.group(2))]
    for u, n in looks:
        if u == "*":
            found = [d for ov in overlays for d in defs.get((ov, n), [])]
        else:
            found = list(defs.get((u, n), []))
        if found:
            native = [d for d in found if not d.pc]
            return native or found
    return []


def decide(plan, fs, p, defs, rows, macros, globals_, overlays):
    rel = fs.rel
    argpos = [i for i, q in enumerate(p.params) if q.name and ARG.fullmatch(q.name)]
    cands = candidates(p, defs, overlays)
    new = {}
    source = None
    if cands:
        same = [d for d in cands if d.types == p.types]
        if not same:
            d = cands[0]
            plan.results.append((rel, p.line, p.name, "mismatch",
                                 f"prototype {fmt_types(p.types)} vs definition {d.where()} {fmt_types(d.types)}"))
            return
        names = {tuple(q.name for q in d.params) for d in same}
        if len(names) > 1:
            plan.results.append((rel, p.line, p.name, "refused",
                                 "ambiguous: definitions with these types name the parameters differently: "
                                 + "; ".join(f"{d.where()} ({', '.join(str(q.name) for q in d.params)})" for d in same)))
            return
        dnames = names.pop()
        for i in argpos:
            if dnames[i] and not ARG.fullmatch(dnames[i]):
                new[i] = dnames[i]
        source = "copied"
        if not new:
            plan.results.append((rel, p.line, p.name, "kept", f"the definition {same[0].where()} uses argN too"))
            return
    else:
        row_unit = "main" if p.unit in ("include", "pc") else p.unit
        m = re.fullmatch(r"(st[0-9a-f]{2}|shl_[0-9a-f]{2}|support|logo)__(\w+)", p.name)
        key = (m.group(1), m.group(2)) if (p.unit == "pc" and m) else (row_unit, p.name)
        names = rows.get(key)
        if key in rows and names is None:
            plan.results.append((rel, p.line, p.name, "refused", "naming rows disagree on the parameter names"))
            return
        if names and len(names) == len(p.params):
            source = "row"
            new = {i: names[i] for i in argpos}
        else:
            source = "dropped"
    if source != "dropped":
        final = [new.get(i, q.name) for i, q in enumerate(p.params)]
        for i, nm in new.items():
            why = refusal(fs, p, nm, final, macros, globals_)
            if why:
                plan.results.append((rel, p.line, p.name, "refused", f"`{nm}` for `{p.params[i].name}`: {why}"))
                return
    edits = plan.edits.setdefault(rel, [])
    if source == "dropped":
        for i in argpos:
            q = p.params[i]
            edits.append(drop_edit(fs.text, q))
        elsewhere = sorted({u for (u, n) in defs if n == p.name})
        plan.results.append((rel, p.line, p.name, "dropped", ", ".join(p.params[i].name for i in argpos)
                             + (f" (a definition of that name in another scope: {', '.join(elsewhere)})" if elsewhere else "")))
    else:
        for i, nm in new.items():
            q = p.params[i]
            edits.append((q.offset, q.name, nm))
        plan.results.append((rel, p.line, p.name, source,
                             ", ".join(f"{p.params[i].name}->{nm}" for i, nm in sorted(new.items()))))


def drop_edit(text, q):
    """Remove the name token and the blanks before it unless they follow `*` or `(` (`s32 arg0` -> `s32`, `u8 *arg1` -> `u8 *`)."""
    start = q.offset
    k = start
    while k > 0 and text[k - 1] in " \t":
        k -= 1
    if k > 0 and text[k - 1] in "*(":
        k = start
    return (k, text[k:start + len(q.name)], "")


def refusal(fs, p, nm, final, macros, globals_):
    if nm in macros:
        return "a macro of that name is defined in src/ or include/"
    if final.count(nm) > 1:
        return "another parameter of the prototype has that name"
    if p.block is not None:
        a, b = p.block if p.block[0] != "open" else (p.block[1], len(fs.code))
        if any(t == nm for o, t in fs.idents_at if a <= o < b and not (p.start <= o < p.end)):
            return "the enclosing function uses that identifier"
    # the function's own definitions in this file do not count: there the name is the parameter itself
    own = [(d.start, getattr(d, "body_end", d.end)) for d in fs.defs if d.name == p.name]
    if (nm in globals_ or nm in fs.globals) and any(t == nm for o, t in fs.idents_at
                                                    if o >= p.end and o not in fs.non_use
                                                    and not any(a <= o <= b for a, b in own)):
        return "a file-scope identifier of the tree that this file uses after the prototype"
    return None


def fmt_types(types):
    ret, params = types
    return f"{ret} ({', '.join(params) or 'void'})"


def apply_edits(text, edits):
    for off, old, new in sorted(edits, key=lambda e: -e[0]):
        if text[off:off + len(old)] != old:
            raise Gap(f"edit at offset {off} expected `{old}`")
        text = text[:off] + new + text[off + len(old):]
    return text


# ---------------------------------------------------------------------------------------------------- output and commits

def report(plan, out):
    per = {}
    for rel, line, name, outcome, detail in plan.results:
        per.setdefault(rel, {}).setdefault(outcome, 0)
        per[rel][outcome] += 1
    for rel, n, nm, why in plan.skipped:
        per.setdefault(rel, {}).setdefault("skipped", 0)
        per[rel]["skipped"] += 1
    keys = ("copied", "row", "dropped", "refused", "mismatch", "kept", "skipped")
    tot = dict.fromkeys(keys, 0)
    game = pc = 0
    for rel in sorted(per):
        c = per[rel]
        for k in keys:
            tot[k] += c.get(k, 0)
        n = sum(c.get(k, 0) for k in keys if k != "skipped")
        if rel.startswith("src/pc/"):
            pc += n
        else:
            game += n
        out.write(f"protonames: {rel}: " + ", ".join(f"{k} {c[k]}" for k in keys if c.get(k)) + "\n")
    for rel, line, name, outcome, detail in plan.results:
        if outcome in ("mismatch", "refused"):
            out.write(f"{outcome.upper()} {rel}:{line} {name}: {detail}\n")
    for rel, line, name, outcome, detail in plan.results:
        if outcome == "dropped" and "another scope" in detail:
            out.write(f"NOTE {rel}:{line} {name}: dropped {detail}\n")
    for rel, line, name, why in plan.skipped:
        out.write(f"SKIPPED {rel}:{line} {name}: {why}\n".replace(" : ", ": "))
    for g in plan.gaps:
        out.write(f"GAP {g}\n")
    nfiles = len([r for r in per if any(per[r].get(k) for k in keys if k != "skipped")])
    out.write(f"protonames: summary: {game + pc} prototypes with argN in {nfiles} files (game {game}, src/pc {pc}): "
              + ", ".join(f"{k} {tot[k]}" for k in keys) + f", GAP {len(plan.gaps)}\n")
    edited = len([r for r in plan.edits if plan.edits[r]])
    out.write(f"protonames: {edited} files would change\n")


def unit_commit_groups(plan):
    groups = {}
    for rel, edits in plan.edits.items():
        if edits:
            groups.setdefault(plan.files[rel].unit, []).append(rel)
    return groups


def write_file(path, text):
    tmp = path.with_name(path.name + ".protonames.tmp")
    tmp.write_text(text)
    os.replace(tmp, path)


def run_git(root, *args):
    return subprocess.run(["git", "-C", str(root), *args], capture_output=True, text=True)


def write_and_commit(root, plan, commit, out):
    groups = unit_commit_groups(plan)
    if commit:
        # The whole index and working tree must be clean (untracked files too), not only the planned files: a change staged
        # elsewhere would otherwise ride into a unit commit (m7-protonames1fix1). The commits also name their paths.
        dirty = run_git(root, "status", "--porcelain", "--untracked-files=all")
        if dirty.returncode != 0 or dirty.stdout.strip():
            out.write("protonames: refused: the tree has uncommitted changes (or git status failed); nothing written:\n"
                      + dirty.stdout + dirty.stderr)
            return 1
    new_text = {}
    for rel, edits in plan.edits.items():
        try:
            new_text[rel] = apply_edits(plan.files[rel].text, edits)
        except Gap as e:
            out.write(f"GAP {rel}: {e}\n")
            return 1
    for unit in sorted(groups):
        rels = sorted(groups[unit])
        for rel in rels:
            write_file(Path(root) / rel, new_text[rel])
        if not commit:
            continue
        n = sum(1 for r in plan.results if r[0] in rels and r[3] in ("copied", "row", "dropped"))
        prefix = PREFIX.get(unit, "shl" if unit.startswith("shl_") else unit)
        msg = (f"[{prefix}] protonames: prototype parameter names in {unit} ({n} prototypes, {len(rels)} files)\n\n"
               "tools/protonames.py --commit: argN names copied from the definitions (or the naming rows), else dropped; no reflow.\n")
        a = run_git(root, "add", "--", *rels)
        c = run_git(root, "commit", "-q", "-m", msg, "--only", "--", *rels) if a.returncode == 0 else a
        if c.returncode != 0:
            reset = run_git(root, "reset", "-q", "--", *rels)
            checkout = run_git(root, "checkout", "--", *rels)
            out.write(f"protonames: commit of unit {unit} failed; stopped:\n{c.stdout}{c.stderr}")
            if reset.returncode != 0 or checkout.returncode != 0:
                out.write(f"GAP unit {unit}: restoring its files from HEAD failed (git reset exit {reset.returncode}, "
                          f"git checkout exit {checkout.returncode}); the tree may hold its edits:\n"
                          f"{reset.stderr}{checkout.stderr}")
            else:
                out.write(f"protonames: unit {unit}: its files were restored from HEAD\n")
            return 1
        out.write(f"protonames: committed {unit} ({n} prototypes, {len(rels)} files)\n")
    return 0


def main(argv=None, out=sys.stdout):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    mode = ap.add_mutually_exclusive_group()
    mode.add_argument("--dry-run", action="store_true", help="report only (the default)")
    mode.add_argument("--write", action="store_true", help="write the files, no commit")
    mode.add_argument("--commit", action="store_true", help="write and commit, one commit per unit")
    ap.add_argument("--unit", action="append", help="limit to these units (main, logo, pc, include, st05, ...)")
    ap.add_argument("--root", default=str(ROOT))
    try:
        args = ap.parse_args(argv)
    except SystemExit as e:
        return 2 if e.code else 0
    root = Path(args.root)
    plan = analyse(root, set(args.unit) if args.unit else None)
    report(plan, out)
    if plan.gaps:
        if args.write or args.commit:
            out.write("protonames: refused: GAP lines above (nothing written)\n")
        return 1
    if args.write or args.commit:
        return write_and_commit(root, plan, args.commit, out)
    return 0


if __name__ == "__main__":
    sys.exit(main())
